#ifndef __HEAD_H__
#define __HEAD_H__

// 导入库头文件
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <conio.h>


// 导入项目头文件
#include "library.h"
#include "list.h"
#include "utils.h"

// 定义宏定义
#define LOG_FILE "log/error.log"    // 报错日志文件
#define libraryS_FILE "data/books.txt"   // 图书信息文件
#define readerS_FILE "data/readers.txt"   // 读者信息文件
#define recordS_FILE "data/records.txt"   // 借阅记录信息文件

// 借阅期限（天）：超过该天数仍未归还即视为逾期
#define BORROW_DAYS     30
// 读者失信状态：0 正常，1 失信
#define DISHONEST_NO    0
#define DISHONEST_YES   1

// 管理员账号密码
#define ADMIN_ID        "tiansuohaoer"
#define ADMIN_PWD       "114514"



#endif
