// Source - https://stackoverflow.com/a/27782733
// Posted by K_K, modified by community. See post 'Timeline' for change history
// Retrieved 2026-12-23, License - CC BY-SA 3.0

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/socket.h>
#include <linux/netlink.h>
#include <unistd.h>

#define NETLINK_USER 31
#define MAX_PAYLOAD  1024 /* maximum payload size */
#define MY_NL_MSG    0x10 /* user message type (>= NLMSG_MIN_TYPE) */

struct sockaddr_nl src_addr, dest_addr;
struct nlmsghdr *nlh = NULL;
struct iovec iov;
int sock_fd;
struct msghdr msg;

int main(void)
{
    const char *payload = "ty menya slyshish?";
    size_t plen = strlen(payload) + 1;
    ssize_t n;

    sock_fd = socket(PF_NETLINK, SOCK_RAW, NETLINK_USER);
    if (sock_fd < 0) {
        perror("socket");
        return 1;
    }

    memset(&src_addr, 0, sizeof(src_addr));
    src_addr.nl_family = AF_NETLINK;
    src_addr.nl_pid = getpid(); /* self pid */

    if (bind(sock_fd, (struct sockaddr *)&src_addr, sizeof(src_addr)) < 0) {
        perror("bind");
        close(sock_fd);
        return 1;
    }

    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.nl_family = AF_NETLINK;
    dest_addr.nl_pid = 0; /* For Linux Kernel */
    dest_addr.nl_groups = 0; /* unicast */

    nlh = (struct nlmsghdr *)malloc(NLMSG_SPACE(MAX_PAYLOAD));
    if (!nlh) {
        perror("malloc");
        close(sock_fd);
        return 1;
    }
    memset(nlh, 0, NLMSG_SPACE(MAX_PAYLOAD));
    nlh->nlmsg_len   = NLMSG_LENGTH(plen);
    nlh->nlmsg_type  = MY_NL_MSG;
    nlh->nlmsg_pid   = getpid();
    nlh->nlmsg_flags = 0;

    memcpy(NLMSG_DATA(nlh), payload, plen);

    iov.iov_base = (void *)nlh;
    iov.iov_len  = nlh->nlmsg_len;
    msg.msg_name    = (void *)&dest_addr;
    msg.msg_namelen = sizeof(dest_addr);
    msg.msg_iov     = &iov;
    msg.msg_iovlen  = 1;

    printf("Sending message to kernel: %s\n", payload);
    if (sendmsg(sock_fd, &msg, 0) < 0) {
        perror("sendmsg");
        free(nlh);
        close(sock_fd);
        return 1;
    }

    printf("Waiting for message from kernel\n");

	iov.iov_base = (void *)nlh;
    iov.iov_len  = NLMSG_SPACE(MAX_PAYLOAD);

    /* Read message from kernel */
    n = recvmsg(sock_fd, &msg, 0);
    if (n < 0) {
        perror("recvmsg");
        free(nlh);
        close(sock_fd);
        return 1;
    }
    printf("Received message payload: %s\n", (char *)NLMSG_DATA(nlh));

    free(nlh);
    close(sock_fd);
    return 0;
}
