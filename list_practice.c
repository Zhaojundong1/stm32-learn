#include <stdio.h>
#include <stdlib.h>

typedef struct Node {
    int data;
    struct Node *next;
} Node;

// 尾插（已有）
Node *list_push_back(Node *head, int value) {
    Node *new_node = (Node *)malloc(sizeof(Node));
    new_node->data = value;
    new_node->next = NULL;
    if (head == NULL) return new_node;
    Node *p = head;
    while (p->next != NULL) p = p->next;
    p->next = new_node;
    return head;
}

// 练习一：头插
Node *list_push_front(Node *head, int value) {
    Node *new_node = (Node *)malloc(sizeof(Node));
    new_node->data = value;
    new_node->next = head;
    return new_node;
}

// 练习二：按位置插入
Node *list_insert_at(Node *head, int index, int value) {
    if (index < 0) return head;
    if (index == 0) return list_push_front(head, value);

    Node *new_node = (Node *)malloc(sizeof(Node));
    new_node->data = value;

    Node *prev = head;
    for (int i = 0; i < index - 1; i++) {
        if (prev == NULL) { free(new_node); return head; }
        prev = prev->next;
    }
    if (prev == NULL) { free(new_node); return head; }

    new_node->next = prev->next;
    prev->next = new_node;
    return head;
}

void list_print(Node *head) {
    Node *p = head;
    while (p != NULL) {
        printf("%d -> ", p->data);
        p = p->next;
    }
    printf("NULL\n");
}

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

    // 先用尾插接 20、30
    head = list_push_back(head, 20);
    head = list_push_back(head, 30);
    printf("尾插后：");
    list_print(head);              // 20 -> 30 -> NULL

    // 头插 10，变成 10 在最前
    head = list_push_front(head, 10);
    printf("头插10后：");
    list_print(head);              // 10 -> 20 -> 30 -> NULL

    // 在位置 1 插入 99（插在 10 和 20 之间）
    head = list_insert_at(head, 1, 99);
    printf("位置1插99后：");
    list_print(head);              // 10 -> 99 -> 20 -> 30 -> NULL

    list_free(head);
    return 0;
}
