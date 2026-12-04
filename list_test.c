#include <stdio.h>
#include <stdlib.h>   // malloc / free

// 节点：数据 + 下一个节点的地址
typedef struct Node {
    int data;
    struct Node *next;
} Node;

// 尾插：在链表末尾加一个新节点
Node *list_push_back(Node *head, int value) {
    Node *new_node = (Node *)malloc(sizeof(Node));
    new_node->data = value;
    new_node->next = NULL;

    if (head == NULL) {          // 空链表：新节点就是头
        return new_node;
    }

    Node *p = head;             // 从头部出发，找最后一个节点
    while (p->next != NULL) {
        p = p->next;            // 一路走到 next 为空的那个
    }
    p->next = new_node;         // 尾节点接上新节点
    return head;
}

// 遍历：从头走到尾，打印每个 data
void list_print(Node *head) {
    Node *p = head;
    while (p != NULL) {
        printf("%d -> ", p->data);
        p = p->next;            // 走到下一个
    }
    printf("NULL\n");
}

// 按值删除第一个匹配的节点
Node *list_remove(Node *head, int value) {
    Node *p = head;
    Node *prev = NULL;

    while (p != NULL) {
        if (p->data == value) {
            if (prev == NULL) {         // 删的是头节点
                head = p->next;
            } else {                    // 删中间或尾部：前一个绕过它
                prev->next = p->next;
            }
            free(p);                    // 释放被删节点
            return head;
        }
        prev = p;
        p = p->next;
    }
    return head;   // 没找到，原样返回
}

// 释放整条链表，防内存泄漏
void list_free(Node *head) {
    Node *p = head;
    while (p != NULL) {
        Node *tmp = p;
        p = p->next;
        free(tmp);
    }
}

int main(void) {
    Node *head = NULL;

    // 尾插 10、20、30
    head = list_push_back(head, 10);
    head = list_push_back(head, 20);
    head = list_push_back(head, 30);

    printf("插入后：");
    list_print(head);          // 10 -> 20 -> 30 -> NULL

    // 删除 20
    head = list_remove(head, 20);
    printf("删除20后：");
    list_print(head);          // 10 -> 30 -> NULL

    // 删除头节点 10
    head = list_remove(head, 10);
    printf("删除10后：");
    list_print(head);          // 30 -> NULL

    list_free(head);           // 收尾释放
    return 0;
}
