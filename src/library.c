#include "../include/head.h"

// 清空输入缓冲区，避免非法字符滞留
static void flushStdin(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

// 时间跳转（测试逾期用，不改动系统时间）
#define TIME_OFFSET_FILE "data/time_offset.txt"
static long g_timeOffsetSec = 0; // 相对真实时间的偏移秒数，正数=快进，0=真实时间

// 取“模拟当前时间”：真实时间 + 跳转偏移
static time_t getSimNow(void)
{
    return time(NULL) + g_timeOffsetSec;
}

// 保存当前时间偏移到文件
static void saveTimeOffset(void)
{
    FILE *fp = fopen(TIME_OFFSET_FILE, "w");
    if (fp == NULL)
        return;
    fprintf(fp, "%ld\n", g_timeOffsetSec);
    fclose(fp);
}

// 按读者id查找结点函数
static Reader *findReaderById(int id)
{
    Reader *p = readerHead;
    while (p != NULL && p->next != NULL)
    {
        if (p->next->id == id)
            return p->next;
        p = p->next;
    }
    return NULL;
}

// 按图书id查找结点
static Book *findBookById(int id)
{
    Book *p = bookHead;
    while (p != NULL && p->next != NULL)
    {
        if (p->next->id == id)
            return p->next;
        p = p->next;
    }
    return NULL;
}

// 按记录id查找结点
static Record *findRecordById(int id)
{
    Record *p = recordHead;
    while (p != NULL && p->next != NULL)
    {
        if (p->next->recordId == id)
            return p->next;
        p = p->next;
    }
    return NULL;
}

// 读者是否存在未归还记录
static int readerHasUnreturned(int readerId)
{
    Record *p = recordHead;
    while (p != NULL && p->next != NULL)
    {
        if (p->next->readerId == readerId && p->next->returnDate[0] == '\0')
            return 1;
        p = p->next;
    }
    return 0;
}

// 借阅记录表头（固定宽度对齐）
static void printRecordHeader(void)
{
    printf("%-8s%-8s%-8s%-20s%-12s\n", "记录id", "读者id", "图书id", "借阅时间", "归还时间");
}

// 打印一行借阅记录，未归还时归还时间显示“未归还”
static void printRecordRow(const Record *r)
{
    char ret[32];
    if (r->returnDate[0] == '\0')
        strcpy(ret, "未归还");
    else
        strcpy(ret, r->returnDate);
    printf("%-8d%-8d%-8d%-20s%-12s\n",
           r->recordId, r->readerId, r->bookId, r->borrowDate, ret);
}

// 时间转换函数
static time_t parseDateStr(const char *s)
{
    struct tm tm;
    int y, mo, d, hh, mm, ss;
    if (s == NULL || s[0] == '\0')
        return (time_t)-1;
    if (sscanf(s, "%d-%d-%d %d:%d:%d", &y, &mo, &d, &hh, &mm, &ss) != 6)
        return (time_t)-1;
    memset(&tm, 0, sizeof(tm));
    tm.tm_year = y - 1900;
    tm.tm_mon = mo - 1;
    tm.tm_mday = d;
    tm.tm_hour = hh;
    tm.tm_min = mm;
    tm.tm_sec = ss;
    return mktime(&tm);
}

// 借阅记录判断逾期函数
static int recordIsOverdue(const Record *r)
{
    time_t now, borrow;
    if (r == NULL || r->returnDate[0] != '\0')
        return 0;
    borrow = parseDateStr(r->borrowDate);
    if (borrow == (time_t)-1)
        return 0;
    now = getSimNow();
    if (borrow > now) // 借阅时间晚于当前时间（回退时间/数据异常），不判为逾期
        return 0;
    if (difftime(now, borrow) > (double)BORROW_DAYS * 24.0 * 3600.0)
        return 1;
    return 0;
}

// 读者判断逾期函数
static int readerHasOverdue(int readerId)
{
    Record *p = recordHead;
    while (p != NULL && p->next != NULL)
    {
        if (p->next->readerId == readerId && recordIsOverdue(p->next))
            return 1;
        p = p->next;
    }
    return 0;
}

// 查看信息时检索逾期未还记录：存在逾期则刷新为失信状态并持久化
static void refreshDishonest(Reader *r)
{
    if (r != NULL && readerHasOverdue(r->id))
    {
        if (r->dishonest != DISHONEST_YES)
        {
            r->dishonest = DISHONEST_YES;
            saveReader();
        }
    }
}

// 保存全部数据到文件
static void saveAll(void)
{
    saveBook();
    saveReader();
    saveRecord();
}

// 保存并退出系统（输入流结束等无法继续的情况）
static void saveAndExit(void)
{
    saveAll();
    exit(0);
}

// 读取一个整数：EOF 退出，非法输入清缓冲并提示后返回 0，成功返回 1
// 读取整数：EOF 退出；非法输入清缓冲并提示 errMsg 后返回 0，成功返回 1
static int readIntMsg(int *out, const char *errMsg)
{
    int rv = scanf("%d", out);
    if (rv == EOF)
        saveAndExit();
    if (rv != 1)
    {
        flushStdin();
        printf("%s\n", errMsg);
        return 0;
    }
    return 1;
}

// 读取一个整数，非法输入提示“输入无效”
static int readInt(int *out)
{
    return readIntMsg(out, "输入无效");
}

// 读取一个不含空格的字符串：EOF 退出，非法输入提示后返回 0
static int readWord(char *buf, int size)
{
    char fmt[16];
    int rv;
    snprintf(fmt, sizeof(fmt), "%%%ds", size - 1);
    rv = scanf(fmt, buf);
    if (rv == EOF)
        saveAndExit();
    if (rv != 1)
    {
        flushStdin();
        printf("输入无效\n");
        return 0;
    }
    return 1;
}

// 读取一整行并去掉换行符：EOF 退出
static void readLine(char *buf, int size)
{
    flushStdin();
    if (fgets(buf, size, stdin) == NULL)
    {
        buf[0] = '\0';
        saveAndExit();
        return;
    }
    buf[strcspn(buf, "\r\n")] = '\0';
}

// 隐藏回显读取密码：最多 size-1 个字符，回车结束
static void readPasswordHidden(char *buf, int size)
{
    int ch, len = 0;
    while (1)
    {
        ch = _getch();
        if (ch == '\r' || ch == '\n')
            break;
        if (ch == '\b')
        {
            if (len > 0)
            {
                len--;
                printf("\b \b");
            }
            continue;
        }
        if (ch == 0 || ch == 0xE0) // 方向键等特殊键，吞掉后续字节
        {
            _getch();
            continue;
        }
        if (len >= size - 1 || ch == '|') // 超长或含分隔符 | 的字符丢弃
            continue;
        buf[len++] = (char)ch;
        printf("*");
    }
    buf[len] = '\0';
    printf("\n");
}

// 打印菜单标题与选项后读取选项：返回 1 读到合法整数，0 表示本次输入非法
static int menuSelect(const char *title, const char *const *items, int count, int *choice)
{
    int i;
    printf("\n%s\n", title);
    for (i = 0; i < count; i++)
        printf("\t%s\n", items[i]);
    return readIntMsg(choice, "输入错误");
}

// 按 id 查目标结点的前驱，找不到返回 NULL
static Book *prevBook(int id)
{
    Book *p = bookHead;
    while (p != NULL && p->next != NULL)
    {
        if (p->next->id == id)
            return p;
        p = p->next;
    }
    return NULL;
}

static Reader *prevReader(int id)
{
    Reader *p = readerHead;
    while (p != NULL && p->next != NULL)
    {
        if (p->next->id == id)
            return p;
        p = p->next;
    }
    return NULL;
}

static Record *prevRecord(int id)
{
    Record *p = recordHead;
    while (p != NULL && p->next != NULL)
    {
        if (p->next->recordId == id)
            return p;
        p = p->next;
    }
    return NULL;
}

// 链表尾部结点（有哑头结点，保证非空）
static Book *tailBook(void)
{
    Book *p = bookHead;
    while (p->next != NULL)
        p = p->next;
    return p;
}

static Reader *tailReader(void)
{
    Reader *p = readerHead;
    while (p->next != NULL)
        p = p->next;
    return p;
}

static void appendBook(Book *node)
{
    node->next = NULL;
    tailBook()->next = node;
}

static void appendReader(Reader *node)
{
    node->next = NULL;
    tailReader()->next = node;
}

static Record *tailRecord(void)
{
    Record *p = recordHead;
    while (p->next != NULL)
        p = p->next;
    return p;
}

static void appendRecord(Record *node)
{
    node->next = NULL;
    tailRecord()->next = node;
}

// 现有最大 id（哑头结点 id 为 0）
static int maxBookId(void)
{
    int maxId = 0;
    Book *p;
    for (p = bookHead; p != NULL; p = p->next)
        if (p->id > maxId)
            maxId = p->id;
    return maxId;
}

static int maxReaderId(void)
{
    int maxId = 0;
    Reader *p;
    for (p = readerHead; p != NULL; p = p->next)
        if (p->id > maxId)
            maxId = p->id;
    return maxId;
}

// 用户名是否已被占用（exceptId 为要排除的读者 id，0 表示不排除）
static int readerNameExists(const char *name, int exceptId)
{
    Reader *p;
    for (p = readerHead; p != NULL && p->next != NULL; p = p->next)
        if (p->next->id != exceptId && strcmp(p->next->name, name) == 0)
            return 1;
    return 0;
}

// 图书表格：表头与一行数据
static void printBookHeader(void)
{
    printf("%-6s%-28s%-18s%-18s%-6s%-6s\n", "图书id", "图书名称", "作者", "出版社", "总数", "库存");
}

static void printBookRow(const Book *b)
{
    printf("%-6d%-28.28s%-18.18s%-18.18s%-6d%-6d\n",
           b->id, b->name, b->author, b->publisher, b->total, b->stock);
}

// 注册功能函数
// 注册功能函数
int registerUser()
{
    Reader *reader, *tail;
    printf("注册\n");
    reader = (Reader *)malloc(sizeof(Reader));
    if (reader == NULL)
    {
        printf("内存分配失败\n");
        return 1;
    }
    printf("请输入用户名\n");
    if (!readWord(reader->name, MAX_READERNAME))
    {
        free(reader);
        return 1;
    }
    // 重名查重
    if (readerNameExists(reader->name, 0))
    {
        free(reader);
        printf("该用户名已存在\n");
        return 1;
    }
    printf("请输入密码：\n");
    readPasswordHidden(reader->password, MAX_READERPASSWORD);
    reader->maxBorrow = MAX_BOOKS;
    reader->borrowed = 0;
    reader->dishonest = DISHONEST_NO;
    tail = tailReader();
    reader->id = tail->id + 1;
    reader->next = NULL;
    tail->next = reader;
    printf("注册成功!id:%d\n", reader->id);
    return 1;
}

// 登录功能函数
// 登录功能函数
int loginUser()
{
    char name[20], password[20];
    Reader *p;
    printf("登录\n请输入账号：\n");
    scanf("%19s", name);
    printf("请输入密码：\n");
    scanf("%19s", password);
    if (strcmp(name, ADMIN_ID) == 0 && strcmp(password, ADMIN_PWD) == 0)
    {
        printf("登录成功，欢迎您，管理员！\n");
        return -1;
    }
    for (p = readerHead; p != NULL && p->next != NULL; p = p->next)
    {
        if (strcmp(p->next->name, name) == 0 && strcmp(p->next->password, password) == 0)
        {
            printf("登录成功，欢迎 %s(id:%d) 使用系统\n", p->next->name, p->next->id);
            return p->next->id;
        }
    }
    printf("账号或密码错误\n");
    return 0;
}

// 管理员功能相关函数
static int bookManage(void);
static int readerManage(void);
static int recordManage(void);
// 管理员菜单功能函数
// 管理员菜单功能函数
int adminMenu()
{
    static const char *const items[] = {
        "1.图书管理", "2.读者管理", "3.借阅记录管理", "4.时间跳转", "0.退出"};
    int choice;
    while (1)
    {
        if (!menuSelect("============管理员面板============", items, 5, &choice))
            continue;
        switch (choice)
        {
        case 1:
            bookManage();
            break;
        case 2:
            readerManage();
            break;
        case 3:
            recordManage();
            break;
        case 4:
            timeTravel();
            break;
        case 0:
            printf("已退出登录，返回登录界面\n");
            saveAll();
            return 1;
        default:
            printf("输入错误\n");
        }
    }
}
// 图书管理子菜单
// 图书管理子菜单
static int bookManage(void)
{
    static const char *const items[] = {
        "1.添加图书", "2.删除图书", "3.修改图书", "4.查看图书信息", "0.返回上级"};
    int choice;
    while (1)
    {
        if (!menuSelect("------------图书管理------------", items, 5, &choice))
            continue;
        switch (choice)
        {
        case 1:
            addBook();
            break;
        case 2:
            deleteBook();
            break;
        case 3:
            modifyBook();
            break;
        case 4:
            viewBook();
            break;
        case 0:
            return 1;
        default:
            printf("输入错误\n");
        }
    }
}
// 读者管理子菜单
// 读者管理子菜单
static int readerManage(void)
{
    static const char *const items[] = {
        "1.添加读者", "2.删除读者", "3.修改读者", "4.查看读者列表", "5.失信状态管理", "0.返回上级"};
    int choice;
    while (1)
    {
        if (!menuSelect("------------读者管理------------", items, 6, &choice))
            continue;
        switch (choice)
        {
        case 1:
            adminAddReader();
            break;
        case 2:
            adminDeleteReader();
            break;
        case 3:
            adminModifyReader();
            break;
        case 4:
            viewReaderList();
            break;
        case 5:
            manageDishonest();
            break;
        case 0:
            return 1;
        default:
            printf("输入错误\n");
        }
    }
}
// 借阅记录管理子菜单
// 借阅记录管理子菜单
static int recordManage(void)
{
    static const char *const items[] = {
        "1.查询全部记录", "2.查询未归还记录", "3.添加借阅记录", "4.删除借阅记录", "5.修改借阅记录", "0.返回上级"};
    int choice;
    while (1)
    {
        if (!menuSelect("------------借阅记录管理------------", items, 6, &choice))
            continue;
        switch (choice)
        {
        case 1:
            viewRecordAll();
            break;
        case 2:
            viewRecordUnreturned();
            break;
        case 3:
            adminAddRecord();
            break;
        case 4:
            adminDeleteRecord();
            break;
        case 5:
            adminModifyRecord();
            break;
        case 0:
            return 1;
        default:
            printf("输入错误\n");
        }
    }
}
// 添加图书功能函数
// 添加图书功能函数
int addBook()
{
    int n, id, num, total;
    printf("\n------------添加图书------------\n");
    printf("您要添加图书的方式：添加新图书请输入1，补充库存请输入2，退出请输入0\n");
    if (!readIntMsg(&n, "输入错误"))
        return 1;
    switch (n)
    {
    case 0:
        printf("退出\n");
        return 1;
    case 1:
    {
        Book *book;
        printf("新增图书\n");
        book = (Book *)malloc(sizeof(Book));
        if (book == NULL)
        {
            printf("内存分配失败\n");
            return 1;
        }
        printf("请输入图书名称：\n");
        scanf("%49s", book->name);
        printf("请输入作者：\n");
        scanf("%19s", book->author);
        printf("请输入出版社：\n");
        scanf("%19s", book->publisher);
        printf("请输入图书总数（正整数，将全部作为初始库存入库）：\n");
        if (!readIntMsg(&total, "图书总数必须为正整数"))
        {
            free(book);
            return 1;
        }
        if (total <= 0)
        {
            free(book);
            printf("图书总数必须为正整数\n");
            return 1;
        }
        book->total = total;
        book->stock = total;
        book->id = maxBookId() + 1;
        appendBook(book);
        printf("添加成功!id:%d\n", book->id);
        return 1;
    }
    case 2:
    {
        Book *book;
        printf("补充库存\n");
        printf("请输入要补充库存的图书id：\n");
        if (!readIntMsg(&id, "图书id必须为整数"))
            return 1;
        if (id == 0)
        {
            printf("已取消补充库存\n");
            return 1;
        }
        book = findBookById(id);
        if (book == NULL)
        {
            printf("补充库存失败：不存在id为%d的图书\n", id);
            return 1;
        }
        printf("目标图书：id=%d，《%s》，作者：%s，出版社：%s\n",
               book->id, book->name, book->author, book->publisher);
        printf("当前库存：%d本，总藏量：%d本\n", book->stock, book->total);
        printf("请输入本次入库数量（正整数，输入0取消）：\n");
        if (!readIntMsg(&num, "入库数量必须为正整数"))
            return 1;
        if (num == 0)
        {
            printf("已取消补充库存\n");
            return 1;
        }
        if (num < 0)
        {
            printf("入库数量必须为正整数\n");
            return 1;
        }
        book->stock += num;
        book->total += num;
        printf("补充库存成功：《%s》新增%d本，现有库存%d本，总藏量%d本\n",
               book->name, num, book->stock, book->total);
        return 1;
    }
    default:
        printf("输入错误\n");
        return 1;
    }
}

// 删除图书功能函数
int deleteBook()
{
    int id, num, op;
    Book *prev, *target;
    char name[MAX_BOOKNAME];

    printf("\n------------删除图书------------\n");
    printf("请输入要删除的书id：\n");
    if (!readInt(&id))
        return 1;

    prev = prevBook(id);
    if (prev == NULL)
    {
        printf("删除失败：未找到该书\n");
        return 1;
    }
    target = prev->next;
    strcpy(name, target->name);
    printf("当前库存：%d，总藏量：%d\n", target->stock, target->total);
    printf("请输入操作：正数:删除对应库存；-1:整条删除该书\n");
    if (!readInt(&num))
        return 1;

    // 删除库存
    if (num > 0)
    {
        if (num > target->stock)
        {
            printf("删除失败：库存不足，当前仅剩 %d 本\n", target->stock);
            return 1;
        }
        printf("确认删除 %d 本《%s》？1确认 0取消：\n", num, name);
        if (!readInt(&op))
            return 1;
        if (op != 1)
        {
            printf("已取消\n");
            return 1;
        }
        target->stock -= num;
        target->total -= num;
        printf("已删除 %d 本《%s》，剩余库存 %d\n", num, name, target->stock);
        saveBook();
        return 1;
    }

    // 整条删除书目
    if (num == -1)
    {
        if (target->total - target->stock > 0)
        {
            printf("删除失败：该书尚有 %d 本未归还，请先收回外借再删除\n",
                   target->total - target->stock);
            return 1;
        }
        printf("确认整条删除《%s》？1确认 0取消：\n", name);
        if (!readInt(&op))
            return 1;
        if (op != 1)
        {
            printf("已取消\n");
            return 1;
        }
        prev->next = target->next;
        free(target);
        printf("《%s》已整条删除\n", name);
        saveBook();
        return 1;
    }
    printf("删除失败：输入无效\n");
    return 1;
}
// 修改图书功能函数
// 修改图书功能函数
int modifyBook()
{
    int id, xg;
    Book *book;
    printf("\n------------修改图书------------\n");
    printf("请输入要修改的图书id：\n");
    if (!readInt(&id))
        return 1;
    book = findBookById(id);
    if (book == NULL)
    {
        printf("修改失败\n");
        return 1;
    }
    printf("请输入要修改的部分\n1:图书名称 2：作者 3：出版社 0：取消\n");
    if (!readInt(&xg))
        return 1;
    switch (xg)
    {
    case 1:
        printf("请输入图书名称：\n");
        scanf("%49s", book->name);
        break;
    case 2:
        printf("请输入作者：\n");
        scanf("%19s", book->author);
        break;
    case 3:
        printf("请输入出版社：\n");
        scanf("%19s", book->publisher);
        break;
    case 0:
        printf("已取消修改");
        break;
    }
    printf("修改成功\n");
    return 1;
}
// 查看图书信息功能函数
// 查看图书信息功能函数
int viewBook()
{
    Book *p;
    printf("\n------------查看图书------------\n");
    printBookHeader();
    for (p = bookHead; p != NULL && p->next != NULL; p = p->next)
        printBookRow(p->next);
    return 1;
}
// 查看借阅记录功能函数
int viewRecord(int readerId)
{
    Record *p = recordHead;
    int found = 0;
    while (p != NULL && p->next != NULL)
    {
        if (readerId == 0 || p->next->readerId == readerId)
        {
            found = 1;
            printf("\n\t记录id：%d\n\t读者id：%d\n\t图书id：%d\n\t借阅时间：%s\n\t归还时间：%s\n",
                   p->next->recordId, p->next->readerId, p->next->bookId, p->next->borrowDate, p->next->returnDate);
        }
        p = p->next;
    }
    if (!found)
        printf("暂无借阅记录\n");
    return 1;
}
// 管理员失信读者管理：查看读者状态，标记失信或解除失信
int manageDishonest()
{
    printf("===== 失信读者管理 =====\n");
    printf("%-8s%-20s%-8s%-8s\n", "id", "用户名", "已借", "状态");
    Reader *p = readerHead;
    if (p == NULL || p->next == NULL)
    {
        printf("暂无读者\n");
        return 1;
    }
    while (p != NULL && p->next != NULL)
    {
        Reader *r = p->next;
        refreshDishonest(r);
        printf("%-8d%-20s%-8d%-8s\n",
               r->id, r->name, r->borrowed,
               r->dishonest == DISHONEST_YES ? "失信" : "正常");
        p = p->next;
    }

    printf("请输入要调整的读者id（输入0返回）：\n");
    int id;
    if (!readInt(&id))
        return 1;
    if (id == 0)
        return 1;

    Reader *r = findReaderById(id);
    if (r == NULL)
    {
        printf("未找到该读者\n");
        return 1;
    }

    printf("当前状态：%s。请选择：1=标记失信  0=解除失信\n",
           r->dishonest == DISHONEST_YES ? "失信" : "正常");
    int op;
    if (!readInt(&op))
        return 1;

    if (op == 1)
    {
        r->dishonest = DISHONEST_YES;
        printf("已将《%s》(id:%d) 标记为失信\n", r->name, r->id);
    }
    else if (op == 0)
    {
        r->dishonest = DISHONEST_NO;
        printf("已解除《%s》(id:%d) 的失信记录\n", r->name, r->id);
    }
    else
    {
        printf("输入无效\n");
        return 1;
    }
    saveReader();
    return 1;
}

/* 借阅记录管理功能函数 */
// 借阅记录列表：onlyUnreturned=1 仅显示未归还，0 显示全部
static int viewRecordList(int onlyUnreturned)
{
    Record *p = recordHead;
    int found = 0;
    printRecordHeader();
    while (p != NULL && p->next != NULL)
    {
        Record *r = p->next;
        if (!onlyUnreturned || r->returnDate[0] == '\0')
        {
            printRecordRow(r);
            found = 1;
        }
        p = p->next;
    }
    if (!found)
        printf(onlyUnreturned ? "暂无未归还记录\n" : "暂无借阅记录\n");
    return 1;
}

// 查询全部借阅记录
int viewRecordAll(void) { return viewRecordList(0); }

// 仅查询未归还记录
int viewRecordUnreturned(void) { return viewRecordList(1); }

// 管理员手动添加借阅记录
// 管理员手动添加借阅记录
int adminAddRecord(void)
{
    int readerId, bookId;
    Record *node;

    printf("===== 添加借阅记录 =====\n");
    printf("请输入读者id：\n");
    if (!readInt(&readerId))
        return 1;
    if (findReaderById(readerId) == NULL)
    {
        printf("读者不存在\n");
        return 1;
    }

    printf("请输入图书id：\n");
    if (!readInt(&bookId))
        return 1;
    if (findBookById(bookId) == NULL)
    {
        printf("图书不存在\n");
        return 1;
    }

    node = (Record *)malloc(sizeof(Record));
    if (node == NULL)
    {
        printf("内存分配失败\n");
        return 1;
    }
    node->readerId = readerId;
    node->bookId = bookId;

    printf("请输入借阅时间(格式 YYYY-MM-DD HH:MM:SS，直接回车取当前时间)：\n");
    readLine(node->borrowDate, sizeof(node->borrowDate));
    if (node->borrowDate[0] == '\0')
    {
        time_t now = getSimNow();
        struct tm *tm = localtime(&now);
        strftime(node->borrowDate, sizeof(node->borrowDate), "%Y-%m-%d %H:%M:%S", tm);
    }
    node->returnDate[0] = '\0'; // 默认未归还

    node->recordId = ++recordHead->recordId;
    appendRecord(node);
    saveRecord();
    printf("添加成功！记录id:%d\n", node->recordId);
    return 1;
}

// 删除借阅记录
// 删除借阅记录
int adminDeleteRecord(void)
{
    int id, op;
    Record *prev, *target;

    printf("===== 删除借阅记录 =====\n");
    printf("请输入要删除的记录id：\n");
    if (!readInt(&id))
        return 1;

    prev = prevRecord(id);
    if (prev == NULL)
    {
        printf("未找到该记录\n");
        return 1;
    }
    target = prev->next;

    printf("确认删除记录id:%d？1确认 0取消：\n", target->recordId);
    if (!readInt(&op))
        return 1;
    if (op != 1)
    {
        printf("已取消\n");
        return 1;
    }

    prev->next = target->next;
    free(target);
    saveRecord();
    printf("记录已删除\n");
    return 1;
}

// 修改借阅记录（读者id、图书id、归还时间；归还时间留空=未归还）
// 修改借阅记录（读者id、图书id、归还时间；归还时间留空=未归还）
int adminModifyRecord(void)
{
    int id, nReader, nBook;
    Record *r;

    printf("===== 修改借阅记录 =====\n");
    printf("请输入要修改的记录id：\n");
    if (!readInt(&id))
        return 1;

    r = findRecordById(id);
    if (r == NULL)
    {
        printf("未找到该记录\n");
        return 1;
    }

    printf("新读者id(原值 %d，输入 -1 不改)：\n", r->readerId);
    if (!readInt(&nReader))
        return 1;
    if (nReader != -1)
    {
        if (findReaderById(nReader) == NULL)
        {
            printf("读者不存在，已取消修改\n");
            return 1;
        }
        r->readerId = nReader;
    }

    printf("新图书id(原值 %d，输入 -1 不改)：\n", r->bookId);
    if (!readInt(&nBook))
        return 1;
    if (nBook != -1)
    {
        if (findBookById(nBook) == NULL)
        {
            printf("图书不存在，已取消修改\n");
            return 1;
        }
        r->bookId = nBook;
    }

    printf("新归还时间(格式 YYYY-MM-DD HH:MM:SS，留空=未归还)：\n");
    readLine(r->returnDate, sizeof(r->returnDate));

    saveRecord();
    printf("修改成功\n");
    return 1;
}

// 管理员添加读者
// 管理员添加读者
int adminAddReader(void)
{
    Reader *reader;

    printf("===== 添加读者 =====\n");
    reader = (Reader *)malloc(sizeof(Reader));
    if (reader == NULL)
    {
        printf("内存分配失败\n");
        return 1;
    }

    printf("请输入用户名：\n");
    if (!readWord(reader->name, MAX_READERNAME))
    {
        free(reader);
        return 1;
    }
    if (readerNameExists(reader->name, 0))
    {
        free(reader);
        printf("该用户名已存在\n");
        return 1;
    }

    printf("请输入密码：\n");
    if (!readWord(reader->password, MAX_READERPASSWORD))
    {
        free(reader);
        return 1;
    }

    reader->id = maxReaderId() + 1;
    reader->maxBorrow = MAX_BOOKS;
    reader->borrowed = 0;
    reader->dishonest = DISHONEST_NO;
    appendReader(reader);

    saveReader();
    printf("添加成功！读者id:%d\n", reader->id);
    return 1;
}

// 管理员删除读者
// 管理员删除读者
int adminDeleteReader(void)
{
    int id, op;
    Reader *prev, *target;

    printf("===== 删除读者 =====\n");
    printf("请输入要删除的读者id：\n");
    if (!readInt(&id))
        return 1;

    prev = prevReader(id);
    if (prev == NULL)
    {
        printf("未找到该读者\n");
        return 1;
    }
    target = prev->next;

    if (readerHasUnreturned(id))
    {
        printf("该读者尚有未归还图书，确定删除吗？未归还的图书将按遗失注销（删除），1确认 0取消：\n");
        if (!readInt(&op))
            return 1;
        if (op != 1)
        {
            printf("已取消\n");
            return 1;
        }

        // 逐条处理未归还记录：对应图书按遗失注销，记录一并清除
        Record *rp = recordHead;
        while (rp != NULL && rp->next != NULL)
        {
            Record *rec = rp->next;
            if (rec->readerId == id && rec->returnDate[0] == '\0')
            {
                Book *book = findBookById(rec->bookId);
                if (book != NULL)
                {
                    char bname[MAX_BOOKNAME];
                    strcpy(bname, book->name);
                    // 遗失一册：总藏量减一，库存不变（该册本就不在库存中）
                    if (book->total > 0)
                        book->total--;
                    printf("《%s》(图书id:%d) 按遗失注销一册\n", bname, rec->bookId);
                    if (book->total <= 0) // 馆藏清零则整条删除该书
                    {
                        Book *bp = prevBook(book->id);
                        if (bp != NULL)
                        {
                            bp->next = book->next;
                            free(book);
                        }
                        printf("《%s》已无馆藏，整条删除\n", bname);
                    }
                }
                rp->next = rec->next; // 摘除该未归还记录
                free(rec);
            }
            else
            {
                rp = rp->next;
            }
        }

        prev->next = target->next;
        free(target);
        saveAll();
        printf("读者已删除，其未归还图书已按遗失处理\n");
        return 1;
    }

    printf("确认删除读者 %s？1确认 0取消：\n", target->name);
    if (!readInt(&op))
        return 1;
    if (op != 1)
    {
        printf("已取消\n");
        return 1;
    }

    prev->next = target->next;
    free(target);
    saveReader();
    printf("读者已删除\n");
    return 1;
}

// 管理员修改读者（用户名、密码）
// 管理员修改读者（用户名、密码）
int adminModifyReader(void)
{
    int id;
    char nname[MAX_READERNAME], npwd[MAX_READERPASSWORD];
    Reader *r;

    printf("===== 修改读者 =====\n");
    printf("请输入要修改的读者id：\n");
    if (!readInt(&id))
        return 1;

    r = findReaderById(id);
    if (r == NULL)
    {
        printf("未找到该读者\n");
        return 1;
    }

    printf("新用户名(原值 %s，输入 -1 不改)：\n", r->name);
    if (!readWord(nname, sizeof(nname)))
        return 1;
    if (strcmp(nname, "-1") != 0)
    {
        if (readerNameExists(nname, id))
        {
            printf("该用户名已被占用\n");
            return 1;
        }
        strcpy(r->name, nname);
    }

    printf("新密码(原值不改请输入 -1)：\n");
    if (!readWord(npwd, sizeof(npwd)))
        return 1;
    if (strcmp(npwd, "-1") != 0)
        strcpy(r->password, npwd);

    saveReader();
    printf("修改成功\n");
    return 1;
}

// 查看读者列表（固定宽度表格）
int viewReaderList(void)
{
    printf("%-8s%-20s%-8s%-8s%-8s\n", "id", "用户名", "已借", "上限", "状态");
    Reader *p = readerHead;
    int found = 0;
    while (p != NULL && p->next != NULL)
    {
        Reader *r = p->next;
        refreshDishonest(r);
        printf("%-8d%-20s%-8d%-8d%-8s\n",
               r->id, r->name, r->borrowed, r->maxBorrow,
               r->dishonest == DISHONEST_YES ? "失信" : "正常");
        found = 1;
        p = p->next;
    }
    if (!found)
        printf("暂无读者\n");
    return 1;
}

// 读者菜单功能函数
// 读者菜单功能函数
int readerMenu(int readerId)
{
    static const char *const items[] = {
        "1.\t借书", "2.\t还书", "3.\t查询图书", "4.\t我的借阅记录", "5.\t查看个人信息", "0.\t退出"};
    int choice;
    while (1)
    {
        if (!menuSelect("---------- 读者中心 ----------", items, 6, &choice))
            continue;
        switch (choice)
        {
        case 1:
            printf("借书\n");
            borrowBook(readerId);
            break;
        case 2:
            printf("还书\n");
            returnBook(readerId);
            break;
        case 3:
            printf("查询图书\n");
            searchBook();
            break;
        case 4:
            printf("我的借阅记录\n");
            viewReaderRecord(readerId);
            break;
        case 5:
            printf("查看个人信息\n");
            viewReaderInfo(readerId);
            break;
        case 0:
            printf("已退出登录，返回登录界面\n");
            saveAll();
            return 1;
        default:
            printf("输入错误\n");
        }
    }
}
// 借书功能函数
// 借书功能函数
int borrowBook(int readerId)
{
    int bookId, op;
    Book *book;
    Reader *reader;
    Record *rec;

    printf("请输入图书id：\n");
    if (!readInt(&bookId))
        return 1;
    book = findBookById(bookId);
    if (book == NULL)
    {
        printf("图书不存在\n");
        return 1;
    }
    reader = findReaderById(readerId);
    if (reader == NULL)
    {
        printf("读者不存在\n");
        return 1;
    }

    // 同一读者不可重复借阅同一本书：必须在逾期/失信判定之前，否则重复借阅会被误判为逾期失信
    for (rec = recordHead; rec != NULL && rec->next != NULL; rec = rec->next)
    {
        if (rec->next->readerId == readerId && rec->next->bookId == bookId &&
            rec->next->returnDate[0] == '\0')
        {
            printf("您已借阅该书且未归还，不能重复借阅（如需再借，请先到“2.还书”归还）\n");
            return 1;
        }
    }

    if (book->stock == 0)
    {
        printf("图书已借完\n");
        return 1;
    }

    // 失信读者禁止借书
    if (reader->dishonest == DISHONEST_YES)
    {
        printf("您因图书逾期未还，已被列入失信名单，暂不可借书，请联系管理员解除\n");
        return 1;
    }
    // 逾期未还，标记失信
    if (readerHasOverdue(readerId))
    {
        reader->dishonest = DISHONEST_YES;
        saveReader();
        printf("您名下有逾期未还的图书，已被列入失信名单，暂不可借书，请先归还逾期图书或联系管理员解除\n");
        return 1;
    }
    if (reader->borrowed >= reader->maxBorrow)
    {
        printf("您已达到最大借阅数量\n");
        return 1;
    }

    printf("\t图书名称：%s\n", book->name);
    printf("\t作者：%s\n", book->author);
    printf("\t出版社：%s\n", book->publisher);
    printf("\t总数：%d\n", book->total);
    printf("\t库存：%d\n", book->stock);
    printf("确认借阅《%s》？输入1确认，0取消\n", book->name);
    if (!readInt(&op))
        return 1;
    if (op != 1)
    {
        printf("借阅取消\n");
        return 1;
    }

    rec = (Record *)malloc(sizeof(Record));
    if (rec == NULL)
    {
        printf("内存分配失败\n");
        return 1;
    }
    book->stock--;
    reader->borrowed++;

    time_t now = getSimNow(); // 与逾期判定使用同一时间基准
    struct tm *tm = localtime(&now);
    rec->recordId = ++recordHead->recordId;
    rec->readerId = readerId;
    rec->bookId = bookId;
    strftime(rec->borrowDate, sizeof(rec->borrowDate), "%Y-%m-%d %H:%M:%S", tm);
    rec->returnDate[0] = '\0';
    appendRecord(rec);

    printf("借阅成功\n");
    return 1;
}
// 还书功能函数
// 还书功能函数
int returnBook(int readerId)
{
    int bookId, op, overdue;
    Record *rec;
    Reader *reader;
    Book *book;

    printf("请输入要归还的图书id：\n");
    if (!readInt(&bookId))
        return 1;

    for (rec = recordHead; rec != NULL && rec->next != NULL; rec = rec->next)
    {
        if (rec->next->readerId == readerId && rec->next->bookId == bookId &&
            rec->next->returnDate[0] == '\0')
            break;
    }
    if (rec == NULL || rec->next == NULL)
    {
        printf("还书失败，没有要归还的该图书！\n");
        return 1;
    }
    overdue = recordIsOverdue(rec->next);

    printf("确认归还id为%d的图书？输入1确认，0取消\n", bookId);
    if (!readInt(&op))
        return 1;
    if (op != 1)
    {
        printf("还书取消\n");
        return 1;
    }

    reader = findReaderById(readerId);
    if (reader == NULL)
    {
        printf("读者不存在\n");
        return 1;
    }
    book = findBookById(bookId);
    if (book == NULL)
    {
        printf("图书不存在\n");
        return 1;
    }

    time_t now = getSimNow(); // 与逾期判定使用同一时间基准
    struct tm *tm = localtime(&now);
    strftime(rec->next->returnDate, sizeof(rec->next->returnDate), "%Y-%m-%d %H:%M:%S", tm);

    if (reader->borrowed > 0)
        reader->borrowed--;
    book->stock++;
    if (overdue)
    {
        reader->dishonest = DISHONEST_YES;
        saveReader();
        printf("提示：该书已逾期归还，您已被列入失信名单，借书功能将被限制,请联系管理员解除\n");
    }
    printf("还书成功\n");
    return 1;
}
// 查询图书功能函数
// 查询图书功能函数
int searchBook()
{
    char sname[MAX_BOOKNAME];
    Book *p;
    int found = 0;

    printf("请输入书名关键字\n");
    readLine(sname, sizeof(sname));
    if (sname[0] == '\0')
    {
        printf("输入内容为空\n");
        return 0;
    }
    for (p = bookHead; p != NULL && p->next != NULL; p = p->next)
    {
        if (strstr(p->next->name, sname) != NULL)
        {
            if (!found)
            {
                printBookHeader();
                found = 1;
            }
            printBookRow(p->next);
        }
    }
    if (!found)
        printf("没有找到相应的图书。\n");
    return 0;
}
// 查看借阅记录功能函数
// 查看借阅记录功能函数
int viewReaderRecord(int readerId)
{
    Record *p;
    int found = 0;

    printRecordHeader();
    for (p = recordHead; p != NULL && p->next != NULL; p = p->next)
    {
        if (p->next->readerId == readerId)
        {
            printRecordRow(p->next);
            found = 1;
        }
    }
    if (!found)
        printf("没有找到对应的借阅记录。\n");
    return 0;
}
// 查看读者信息功能函数
// 查看读者信息功能函数
int viewReaderInfo(int readerId)
{
    Reader *r = findReaderById(readerId);
    if (r == NULL)
    {
        printf("未找到对应读者\n");
        return 0;
    }
    refreshDishonest(r);
    printf("\t编号：%d\n\t用户名：%s\n\t已借：%d\n\t可借上限：%d\n\t状态：%s\n",
           r->id, r->name, r->borrowed, r->maxBorrow,
           r->dishonest == DISHONEST_YES ? "失信" : "正常");
    return 1;
}

// 加载图书信息
int loadBook()
{
    FILE *fp;
    Book *node, *tail;
    int id, total, stock;
    char name[50], author[20], publisher[20];
    fp = fopen(libraryS_FILE, "r");
    if (fp == NULL)
    {
        printf("文件打开失败\n");
        return 1;
    }
    tail = bookHead;
    if (tail == NULL)
    {
        fclose(fp);
        return 1;
    }
    while (fscanf(fp, "%d|%49[^|]|%19[^|]|%19[^|]|%d|%d",
                  &id, name, author, publisher, &total, &stock) == 6)
    {
        node = (Book *)malloc(sizeof(Book));
        if (node == NULL)
        {
            fclose(fp);
            return 1;
        }
        node->id = id;
        node->total = total;
        node->stock = stock;
        strcpy(node->name, name);
        strcpy(node->author, author);
        strcpy(node->publisher, publisher);
        node->next = NULL;
        tail->next = node;
        tail = node;
    }
    fclose(fp);
    return 0;
}
// 保存图书信息
int saveBook()
{
    FILE *fp;
    Book *p = bookHead;
    fp = fopen(libraryS_FILE, "w");
    if (fp == NULL)
    {
        printf("文件打开失败\n");
        return 1;
    }
    for (p = p->next; p != NULL; p = p->next)
    {
        fprintf(fp, "%d|%s|%s|%s|%d|%d\n",
                p->id, p->name, p->author,
                p->publisher, p->total, p->stock);
    }
    fclose(fp);
    return 0;
}
// 加载读者信息
int loadReader()
{
    FILE *fp;
    Reader *node, *tail;
    char line[128];
    fp = fopen(readerS_FILE, "r");
    if (fp == NULL)
    {
        printf("文件打开失败\n");
        return 1;
    }
    tail = readerHead;
    if (tail == NULL)
    {
        fclose(fp);
        return 1;
    }
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        char *tok[5] = {NULL};
        int k = 0;
        char *t = strtok(line, "|\r\n");
        while (t != NULL && k < 5)
        {
            tok[k++] = t;
            t = strtok(NULL, "|\r\n");
        }
        if (k < 4)
            continue;

        node = (Reader *)malloc(sizeof(Reader));
        if (node == NULL)
        {
            fclose(fp);
            return 1;
        }
        node->id = atoi(tok[0]);
        strcpy(node->name, tok[1]);
        strcpy(node->password, tok[2]);
        node->borrowed = atoi(tok[3]);
        /* 旧数据文件只有 4 个字段，缺失信标记时默认正常 */
        node->dishonest = (k == 5) ? atoi(tok[4]) : DISHONEST_NO;
        node->maxBorrow = MAX_BOOKS;
        node->next = NULL;
        tail->next = node;
        tail = node;
    }
    fclose(fp);
    return 0;
}
// 保存读者信息
int saveReader()
{
    FILE *fp;
    Reader *p = readerHead;
    fp = fopen(readerS_FILE, "w");
    if (fp == NULL)
    {
        printf("文件打开失败\n");
        return 1;
    }
    for (p = p->next; p != NULL; p = p->next)
    {
        fprintf(fp, "%d|%s|%s|%d|%d\n",
                p->id, p->name, p->password, p->borrowed, p->dishonest);
    }
    fclose(fp);
    return 0;
}
// 加载借阅记录信息
int loadRecord()
{
    FILE *fp;
    Record *node, *tail;
    char line[128];
    fp = fopen(recordS_FILE, "r");
    if (fp == NULL)
    {
        printf("文件打开失败\n");
        return 1;
    }
    tail = recordHead;
    if (tail == NULL)
    {
        fclose(fp);
        return 1;
    }
    recordHead->recordId = 0;
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        int readerId, bookId;
        char borrowDate[32] = "", returnDate[32] = "";
        char *tok[4] = {NULL};
        int k = 0;
        char *t = strtok(line, "|\r\n");
        while (t != NULL && k < 4)
        {
            tok[k++] = t;
            t = strtok(NULL, "|\r\n");
        }
        if (k < 3)
            continue;

        readerId = atoi(tok[0]);
        bookId = atoi(tok[1]);
        strncpy(borrowDate, tok[2], 31);
        borrowDate[31] = '\0';
        if (k == 4)
        {
            strncpy(returnDate, tok[3], 31);
            returnDate[31] = '\0';
        }

        node = (Record *)malloc(sizeof(Record));
        if (node == NULL)
        {
            fclose(fp);
            return 1;
        }
        recordHead->recordId++;
        node->recordId = recordHead->recordId;
        node->readerId = readerId;
        node->bookId = bookId;
        strcpy(node->borrowDate, borrowDate);
        strcpy(node->returnDate, returnDate);
        node->next = NULL;
        tail->next = node;
        tail = node;
    }
    fclose(fp);
    return 0;
}
// 保存借阅记录信息
int saveRecord()
{
    FILE *fp;
    Record *p = recordHead;
    fp = fopen(recordS_FILE, "w");
    if (fp == NULL)
    {
        printf("文件打开失败\n");
        return 1;
    }
    for (p = p->next; p != NULL; p = p->next)
    {
        fprintf(fp, "%d|%d|%s|%s\n",
                p->readerId, p->bookId, p->borrowDate, p->returnDate);
    }
    fclose(fp);
    return 0;
}

// 启动时读取已保存的时间偏移（非 static，供 main 调用）
void initTimeOffset(void)
{
    FILE *fp = fopen(TIME_OFFSET_FILE, "r");
    if (fp == NULL)
    {
        g_timeOffsetSec = 0;
        return;
    }
    if (fscanf(fp, "%ld", &g_timeOffsetSec) != 1)
        g_timeOffsetSec = 0;
    fclose(fp);
}

// 管理员时间跳转：快进/回退天数，用于验证逾期失信（仅偏移时间，不改系统时间）
// 管理员时间跳转：快进/回退天数，用于验证逾期失信（仅偏移时间，不改系统时间）
int timeTravel()
{
    int days;
    time_t simNow;
    struct tm *tm;
    char buf[32];

    printf("===== 时间跳转（测试逾期用） =====\n");
    printf("当前时间偏移：%ld 天\n", g_timeOffsetSec / (24L * 3600L));
    if (g_timeOffsetSec != 0)
        printf("注意：当前处于时间跳转状态，借阅与逾期判定都按模拟时间计算；测试完成后请输入 0 恢复真实时间。\n");
    printf("请输入要快进的天数（正数快进，负数回退，输入 0 恢复真实时间）：\n");
    if (!readInt(&days))
        return 1;

    if (days == 0)
        g_timeOffsetSec = 0;
    else
        g_timeOffsetSec += (long)days * 24L * 3600L;
    saveTimeOffset();

    simNow = getSimNow();
    tm = localtime(&simNow);
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tm);
    printf("跳转后模拟当前时间：%s（偏移 %ld 天）\n", buf, g_timeOffsetSec / (24L * 3600L));
    return 1;
}
