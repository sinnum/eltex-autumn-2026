// Source - https://stackoverflow.com/a/27782733
// Posted by K_K, modified by community. See post 'Timeline' for change history
// Retrieved 2026-12-23, License - CC BY-SA 3.0

#include <linux/module.h>
#include <net/sock.h>
#include <linux/netlink.h>
#include <linux/skbuff.h>
#include <net/net_namespace.h>

#define NETLINK_USER 31
#define MY_NL_MSG    0x10 /* user message type (>= NLMSG_MIN_TYPE) */

static struct sock *nl_sk = NULL;

static void hello_nl_recv_msg(struct sk_buff *skb)
{
    struct nlmsghdr *nlh;
    u32 pid;
    struct sk_buff *skb_out;
    int msg_size;
    const char *msg = "yadro uslyshalo tebya, zhdi otvet.. vot on";
    int res;

    pr_info("Entering: %s\n", __func__);

    nlh = (struct nlmsghdr *)skb->data;
    pr_info("Netlink received msg payload: %s\n",
            (char *)nlmsg_data(nlh));
    pid = nlh->nlmsg_pid; /* pid of sending process */

    msg_size = strlen(msg) + 1; /* +1 — включить '\0' */

    skb_out = nlmsg_new(msg_size, 0);
    if (!skb_out) {
        pr_err("Failed to allocate new skb\n");
        return;
    }

    nlh = nlmsg_put(skb_out, 0, 0, MY_NL_MSG, msg_size, 0);
    if (!nlh) {
        pr_err("Failed to put nlmsghdr\n");
        nlmsg_free(skb_out);
        return;
    }
    NETLINK_CB(skb_out).dst_group = 0; /* not in mcast group */
    memcpy(nlmsg_data(nlh), msg, msg_size);

    res = nlmsg_unicast(nl_sk, skb_out, pid);
    if (res < 0)
        pr_err("Error while sending back to user: %d\n", res);
}

static struct netlink_kernel_cfg cfg = {
    .groups = 1,
    .input  = hello_nl_recv_msg,
};

static int __init hello_init(void)
{
    pr_info("Entering: %s\n", __func__);

    nl_sk = netlink_kernel_create(&init_net, NETLINK_USER, &cfg);
    if (!nl_sk) {
        pr_alert("Error creating socket\n");
        return -ENOMEM;
    }

    return 0;
}

static void __exit hello_exit(void)
{
    pr_info("exiting hello module\n");
    if (nl_sk)
        netlink_kernel_release(nl_sk);
}

module_init(hello_init);
module_exit(hello_exit);

MODULE_LICENSE("GPL");
