#ifndef __LIST_H__
#define __LIST_H__


#define MAX_BOOKS 3



// 声明函数

#define MAX_BOOKNAME 50
#define MAX_BOOKAUTHOR 20
#define MAX_BOOKPUBLISHER 20
//定义图书结构体
typedef struct DYBook{
    int  id;
    char name[MAX_BOOKNAME];
    char author[MAX_BOOKAUTHOR];
    char publisher[MAX_BOOKPUBLISHER];
    int  total;
    int  stock;  
    struct DYBook *next;
}Book;
extern Book *bookHead;

#define MAX_READERNAME 20
#define MAX_READERPASSWORD 20
//定义读者结构体
typedef struct DYReader{
    int  id;
    char name[MAX_READERNAME];
    char password[MAX_READERPASSWORD];
    int  maxBorrow;
    int  borrowed;
    int  dishonest;//0正常1失信
    struct DYReader *next;
}Reader;
extern Reader *readerHead;


//定义借阅记录结构体
typedef struct DYRecord{
    int recordId;
    int readerId;
    int bookId;
    char borrowDate[32];
    char returnDate[32];
    struct DYRecord *next;
}Record;
extern Record *recordHead;


Book *createBookHead();
Reader *createReaderHead();
Record *createRecordHead();



#endif // __LIST_H__
