#include "../include/head.h"

Book *bookHead = NULL;
Reader *readerHead = NULL;
Record *recordHead = NULL;

//刷新主函数输入缓冲区
static void flushMainStdin(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

// 保存全部数据并结束程序
static void saveAndExit(void)
{
    saveBook();
    saveReader();
    saveRecord();
    exit(0);
}

int main()
{
    bookHead = createBookHead();
    readerHead = createReaderHead();
    recordHead = createRecordHead();
    if (bookHead == NULL || readerHead == NULL || recordHead == NULL)
    {
        printf("链表头创建失败\n");
        return 1;
    }
    printf("欢迎来到图书馆管理系统!\n");
    loadBook();
    loadReader();
    loadRecord();
    initTimeOffset();
    int flag1 = 1;
    while (flag1 >= 0)
    {
        printf("请登录或注册\n");
        printf("\t1.登录\n");
        printf("\t2.注册\n");
        printf("\t0.退出\n");
        int choice1;
        int rv1 = scanf("%d", &choice1);
        if (rv1 == EOF)
            saveAndExit();
        if (rv1 != 1)
        {
            printf("输入错误\n");
            flushMainStdin();
            continue;
        }
        switch (choice1)
        {
        case 1:
            flag1 = loginUser();
            if (flag1 == -1)
            {
                adminMenu();
                flag1 = 1; // 管理员退出登录后回到登录界面
            }
            else if (flag1 > 0)
            {
                readerMenu(flag1);
                flag1 = 1; // 读者退出登录后回到登录界面
            }
            break;
        case 2:
            flag1 = registerUser();
            break;
        case 0:
            saveAndExit();
            break;
        default:
            printf("输入错误\n");
            break;
        }
    }
}

