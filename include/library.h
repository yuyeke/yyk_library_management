#ifndef __LIBRARY_H__
#define __LIBRARY_H__






//登录功能函数
int loginUser();
//注册功能函数
int registerUser();

//管理员菜单功能函数
int adminMenu();
//添加图书功能函数
int addBook();
//删除图书功能函数
int deleteBook();
//修改图书功能函数
int modifyBook();
//查看图书信息功能函数
int viewBook();
//查看借阅记录功能函数
int viewRecord(int readerId);
//管理失信读者功能函数
int manageDishonest();
// 管理员时间跳转（测试逾期）
int timeTravel();
void initTimeOffset(void);


//读者菜单功能函数
int readerMenu(int readerId);
//借书功能函数
int borrowBook(int readerId);
//还书功能函数
int returnBook(int readerId);
//搜索图书功能函数
int searchBook();
//查看借阅记录功能函数
int viewReaderRecord(int readerId);
//查看读者信息功能函数
int viewReaderInfo(int readerId);


//管理员：读者管理
int adminAddReader();
int adminDeleteReader();
int adminModifyReader();
int viewReaderList();
//管理员：借阅记录管理
int viewRecordAll(void);
int viewRecordUnreturned(void);
int adminAddRecord(void);
int adminDeleteRecord(void);
int adminModifyRecord(void);

//文件持久化功能函数
int loadBook();
int saveBook();
int loadReader();
int saveReader();
int loadRecord();
int saveRecord();














#endif // __LIBRARY_H__
