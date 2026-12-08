#include "../include/head.h"


// 创建图书链表的哑头结点，成功返回头指针，失败返回 NULL
Book *createBookHead()
{
    Book *head = (Book *)malloc(sizeof(Book));
    if (head == NULL) {
        return NULL;
    }
    head->id       = 0;
    head->name[0]      = '\0';
    head->author[0]    = '\0';
    head->publisher[0] = '\0';
    head->total    = 0;
    head->stock    = 0;
    head->next     = NULL;
    return head;
}

// 创建读者链表的哑头结点，成功返回头指针，失败返回 NULL
Reader *createReaderHead()
{
    Reader *head = (Reader *)malloc(sizeof(Reader));
    if (head == NULL) {
        return NULL;
    }
    head->id       = 0;
    head->name[0]      = '\0';
    head->password[0] = '\0';
    head->maxBorrow = MAX_BOOKS;
    head->borrowed = 0;
    head->dishonest = DISHONEST_NO;
    head->next     = NULL;
    return head;
}


// 创建借阅记录链表的哑头结点，成功返回头指针，失败返回 NULL
Record *createRecordHead()
{
    Record *head = (Record *)malloc(sizeof(Record));
    if (head == NULL) {
        return NULL;
    }
    head->recordId = 0;
    head->readerId = 0;
    head->bookId   = 0;
    head->borrowDate[0] = '\0';
    head->returnDate[0] = '\0';
    head->next     = NULL;
    return head;
}