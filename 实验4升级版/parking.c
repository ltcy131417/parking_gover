#define _CRT_SECURE_NO_WARNINGS 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ===================== 全局可配置宏 =====================
#define LICENSE_LEN    20
#define MAX_PARK_NUM   5       // 停车场最大车位
#define FEE_NORMAL     2.0     // 普通时段单价
#define FEE_PEAK       3.5     // 高峰时段单价
#define PEAK_START     8       // 高峰开始时间
#define PEAK_END       18      // 高峰结束时间
#define PARK_LOG       "park_log.txt"
#define OP_LOG         "operate_log.txt"

// ===================== 控制台颜色美化 =====================
#define RED    "\033[0;31m"
#define GREEN  "\033[0;32m"
#define YELLOW "\033[1;33m"
#define BLUE   "\033[0;34m"
#define WHITE  "\033[1;37m"
#define RESET  "\033[0m"

// ===================== 数据结构定义 =====================
typedef struct Car
{
    char license[LICENSE_LEN];
    int  arriveTime;
    int  leaveTime;
} Car;

// 链式栈 - 停车场
typedef struct StackNode
{
    Car data;
    struct StackNode* next;
} StackNode;
StackNode* parkTop = NULL;

// 链式队列 - 场外便道
typedef struct QueueNode
{
    Car data;
    struct QueueNode* next;
} QueueNode;

typedef struct Queue
{
    QueueNode* front;
    QueueNode* rear;
} Queue;
Queue waitQueue;

// ===================== 函数声明 =====================
// 工具函数
void initSystem(void);
void clearInputBuf(void);
int  isCarInPark(const char* plate);
int  isCarInQueue(const char* plate);
void writeOperateLog(const char* op, const char* plate, int t);

// 栈操作
int  push(StackNode** top, Car car);
Car  pop(StackNode** top);
int  getStackSize(StackNode* top);
void DestroyStack(StackNode** top);

// 队列操作
void enqueue(Queue* q, Car car);
Car  dequeue(Queue* q);
int  getQueueSize(Queue* q);
void DestroyQueue(Queue* q);
void ClearQueue(Queue* q);

// 核心业务
void CarArrive(void);
void CarLeave(void);
void ShowAllStatus(void);
void SearchCar(void);
void ClearPark(void);
void RandomPlate(char* plate);

// 文件读写
void SaveParkData(void);
void LoadParkData(void);

// ===================== 工具函数实现 =====================
// 初始化系统、随机数、队列
void initSystem(void)
{
    waitQueue.front = waitQueue.rear = NULL;
    srand((unsigned int)time(NULL));
}

// 清空输入缓冲区，避免粘连
void clearInputBuf(void)
{
    while (getchar() != '\n');
}

// 判断车辆是否已在停车场
int isCarInPark(const char* plate)
{
    StackNode* p = parkTop;
    while (p != NULL)
    {
        if (strcmp(p->data.license, plate) == 0)
            return 1;
        p = p->next;
    }
    return 0;
}

// 判断车辆是否已在便道队列
int isCarInQueue(const char* plate)
{
    QueueNode* q = waitQueue.front;
    while (q != NULL)
    {
        if (strcmp(q->data.license, plate) == 0)
            return 1;
        q = q->next;
    }
    return 0;
}

// 写入操作日志
void writeOperateLog(const char* op, const char* plate, int t)
{
    FILE* fp = fopen(OP_LOG, "a");
    if (fp == NULL) return;
    fprintf(fp, "操作:%-8s 车牌:%-10s 时间:%d\n", op, plate, t);
    fclose(fp);
}

// 随机生成车牌号 格式：粤A+3位数字
void RandomPlate(char* plate)
{
    char area[] = "粤ABCDE";
    int num1 = rand() % 10;
    int num2 = rand() % 10;
    int num3 = rand() % 10;
    sprintf(plate, "%cA%d%d%d", area[rand() % strlen(area)], num1, num2, num3);
}

// ===================== 栈操作函数 =====================
int push(StackNode** top, Car car)
{
    StackNode* newNode = (StackNode*)malloc(sizeof(StackNode));
    if (newNode == NULL)
    {
        printf(RED "内存分配失败！\n" RESET);
        return 0;
    }
    newNode->data = car;
    newNode->next = *top;
    *top = newNode;
    return 1;
}

Car pop(StackNode** top)
{
    StackNode* temp = *top;
    Car car = temp->data;
    *top = (*top)->next;
    free(temp);
    return car;
}

int getStackSize(StackNode* top)
{
    int cnt = 0;
    StackNode* p = top;
    while (p != NULL)
    {
        cnt++;
        p = p->next;
    }
    return cnt;
}

void DestroyStack(StackNode** top)
{
    while (*top != NULL)
        pop(top);
}

// ===================== 队列操作函数 =====================
void enqueue(Queue* q, Car car)
{
    QueueNode* newNode = (QueueNode*)malloc(sizeof(QueueNode));
    if (newNode == NULL)
    {
        printf(RED "内存分配失败！\n" RESET);
        return;
    }
    newNode->data = car;
    newNode->next = NULL;
    if (q->rear == NULL)
        q->front = q->rear = newNode;
    else
    {
        q->rear->next = newNode;
        q->rear = newNode;
    }
}

Car dequeue(Queue* q)
{
    QueueNode* temp = q->front;
    Car car = temp->data;
    q->front = q->front->next;
    if (q->front == NULL)
        q->rear = NULL;
    free(temp);
    return car;
}

int getQueueSize(Queue* q)
{
    int cnt = 0;
    QueueNode* p = q->front;
    while (p != NULL)
    {
        cnt++;
        p = p->next;
    }
    return cnt;
}

void DestroyQueue(Queue* q)
{
    while (q->front != NULL)
        dequeue(q);
}

// 清空便道队列
void ClearQueue(Queue* q)
{
    DestroyQueue(q);
    printf(GREEN "便道等候车辆已全部清空！\n" RESET);
}

// ===================== 核心业务功能 =====================
// 车辆到达：手动/随机车牌双模式
void CarArrive(void)
{
    Car car;
    int mode;
    printf(YELLOW "\n===== 车辆入场登记 =====\n" RESET);
    printf("1. 手动输入车牌号\n");
    printf("2. 系统随机生成车牌号\n");
    printf("请选择录入方式：");

    while (scanf("%d", &mode) != 1 || mode < 1 || mode > 2)
    {
        clearInputBuf();
        printf(RED "输入有误，请选择 1 或 2：" RESET);
    }

    if (mode == 1)
    {
        printf("请输入车牌号：");
        scanf("%s", car.license);
        if (strlen(car.license) < 2 || strlen(car.license) >= LICENSE_LEN)
        {
            printf(RED "车牌号长度非法！\n" RESET);
            return;
        }
    }
    else
    {
        RandomPlate(car.license);
        printf(GREEN "系统随机生成车牌：%s\n" RESET, car.license);
    }

    // 查重：不能同时在车场/便道
    if (isCarInPark(car.license))
    {
        printf(RED "该车辆已在停车场，禁止重复入场！\n" RESET);
        return;
    }
    if (isCarInQueue(car.license))
    {
        printf(RED "该车辆已在便道排队，禁止重复入场！\n" RESET);
        return;
    }

    // 输入到达时间（限制 0~24）
    printf("请输入到达时间(0-24)：");
    while (scanf("%d", &car.arriveTime) != 1 || car.arriveTime < 0 || car.arriveTime > 24)
    {
        clearInputBuf();
        printf(RED "时间非法，请输入 0~24 的整数：" RESET);
    }
    car.leaveTime = 0;

    int parkCnt = getStackSize(parkTop);
    if (parkCnt < MAX_PARK_NUM)
    {
        push(&parkTop, car);
        printf(GREEN "车辆 %s 成功驶入停车场！当前车位：%d/%d\n" RESET,
            car.license, parkCnt + 1, MAX_PARK_NUM);
        writeOperateLog("车辆入场", car.license, car.arriveTime);
    }
    else
    {
        enqueue(&waitQueue, car);
        printf(YELLOW "停车场已满，%s 进入便道等候\n" RESET, car.license);
        writeOperateLog("进入便道", car.license, car.arriveTime);
    }
}

// 车辆离开 + 分时段计费
void CarLeave(void)
{
    char target[LICENSE_LEN];
    int leaveT;
    printf(YELLOW "\n===== 车辆离场结算 =====\n" RESET);
    if (getStackSize(parkTop) == 0)
    {
        printf(RED "停车场暂无车辆，无需离场操作！\n" RESET);
        return;
    }

    printf("请输入离场车牌号：");
    scanf("%s", target);
    printf("请输入离开时间(0-24)：");
    while (scanf("%d", &leaveT) != 1 || leaveT < 0 || leaveT > 24)
    {
        clearInputBuf();
        printf(RED "时间非法，请输入 0~24 的整数：" RESET);
    }

    StackNode* tempStack = NULL;
    int findFlag = 0;
    Car outCar;

    // 遍历查找目标车辆
    while (parkTop != NULL)
    {
        outCar = pop(&parkTop);
        if (strcmp(outCar.license, target) == 0)
        {
            // 时间顺序校验
            if (leaveT <= outCar.arriveTime)
            {
                printf(RED "错误：离开时间必须晚于到达时间！\n" RESET);
                push(&tempStack, outCar);
                while (tempStack != NULL)
                    push(&parkTop, pop(&tempStack));
                return;
            }
            findFlag = 1;
            int duration = leaveT - outCar.arriveTime;
            double totalFee = 0.0;

            // 分时段计费
            if (outCar.arriveTime >= PEAK_START && outCar.arriveTime <= PEAK_END)
                totalFee = duration * FEE_PEAK;
            else
                totalFee = duration * FEE_NORMAL;

            printf(GREEN "车辆 %s 离场成功\n" RESET, outCar.license);
            printf("停留时长：%d 单位时间\n", duration);
            printf("计费标准：%s时段 单价:%.2f 元\n",
                (outCar.arriveTime >= PEAK_START && outCar.arriveTime <= PEAK_END) ? "高峰" : "普通",
                (outCar.arriveTime >= PEAK_START && outCar.arriveTime <= PEAK_END) ? FEE_PEAK : FEE_NORMAL);
            printf("本次费用：%.2f 元\n", totalFee);
            writeOperateLog("车辆离场", target, leaveT);
            break;
        }
        else
        {
            push(&tempStack, outCar);
        }
    }

    if (!findFlag)
        printf(RED "未找到车牌号为 %s 的车辆！\n" RESET, target);

    // 恢复停车场原有车辆
    while (tempStack != NULL)
        push(&parkTop, pop(&tempStack));

    // 便道车辆补位
    if (waitQueue.front != NULL)
    {
        Car c = dequeue(&waitQueue);
        push(&parkTop, c);
        printf(GREEN "便道车辆 %s 自动驶入停车场\n" RESET, c.license);
        writeOperateLog("便道入场", c.license, c.arriveTime);
    }
}

// 查看全部状态 + 全局统计
void ShowAllStatus(void)
{
    int parkCnt = getStackSize(parkTop);
    int queueCnt = getQueueSize(&waitQueue);

    printf(BLUE "\n========== 停车场全局状态 ==========\n" RESET);
    printf("总车位：%d | 已停车：%d | 空位：%d\n", MAX_PARK_NUM, parkCnt, MAX_PARK_NUM - parkCnt);
    printf("便道等候车辆数：%d\n\n", queueCnt);

    printf(YELLOW "---------- 场内车辆 ----------\n" RESET);
    if (parkTop == NULL)
        printf("停车场为空\n");
    else
    {
        StackNode* p = parkTop;
        int idx = 1;
        while (p != NULL)
        {
            printf("%d. 车牌：%s  到达时间：%d\n", idx++, p->data.license, p->data.arriveTime);
            p = p->next;
        }
    }

    printf(YELLOW "\n---------- 便道等候车辆 ----------\n" RESET);
    if (waitQueue.front == NULL)
        printf("便道暂无等候车辆\n");
    else
    {
        QueueNode* q = waitQueue.front;
        int idx = 1;
        while (q != NULL)
        {
            printf("%d. 车牌：%s  到达时间：%d\n", idx++, q->data.license, q->data.arriveTime);
            q = q->next;
        }
    }
}

// 根据车牌查询单辆车信息
void SearchCar(void)
{
    char plate[LICENSE_LEN];
    printf(YELLOW "\n===== 车辆信息查询 =====\n" RESET);
    printf("请输入要查询的车牌号：");
    scanf("%s", plate);

    // 先查停车场
    StackNode* p = parkTop;
    int flag = 0;
    while (p != NULL)
    {
        if (strcmp(p->data.license, plate) == 0)
        {
            printf(GREEN "查询结果【停车场内】\n" RESET);
            printf("车牌号：%s\n到达时间：%d\n", p->data.license, p->data.arriveTime);
            flag = 1;
            break;
        }
        p = p->next;
    }
    if (flag) return;

    // 再查便道
    QueueNode* q = waitQueue.front;
    while (q != NULL)
    {
        if (strcmp(q->data.license, plate) == 0)
        {
            printf(GREEN "查询结果【便道等候中】\n" RESET);
            printf("车牌号：%s\n到达时间：%d\n", q->data.license, q->data.arriveTime);
            flag = 1;
            break;
        }
        q = q->next;
    }
    if (!flag)
        printf(RED "未查询到该车辆信息！\n" RESET);
}

// 清空整个停车场
void ClearPark(void)
{
    char ch;
    printf(RED "\n警告：即将清空停车场所有车辆！是否继续？(Y/N)：" RESET);
    scanf(" %c", &ch);
    if (ch == 'Y' || ch == 'y')
    {
        DestroyStack(&parkTop);
        printf(GREEN "停车场已全部清空！\n" RESET);
    }
    else
        printf("已取消清空操作\n");
}

// ===================== 文件持久化 =====================
void SaveParkData(void)
{
    FILE* fp = fopen(PARK_LOG, "w");
    if (fp == NULL) return;
    StackNode* p = parkTop;
    while (p != NULL)
    {
        fprintf(fp, "%s %d %d\n", p->data.license, p->data.arriveTime, p->data.leaveTime);
        p = p->next;
    }
    fclose(fp);
}

void LoadParkData(void)
{
    FILE* fp = fopen(PARK_LOG, "r");
    if (fp == NULL) return;
    Car car;
    while (fscanf(fp, "%s %d %d", car.license, &car.arriveTime, &car.leaveTime) == 3)
        push(&parkTop, car);
    fclose(fp);
}

// ===================== 主函数 & 多级菜单 =====================
int main(void)
{
    initSystem();
    LoadParkData();
    int choice;

    printf(GREEN "========== 增强版停车场管理系统 ==========\n" RESET);
    printf("高峰时段：%d:00-%d:00 | 高峰单价：%.2f 普通单价：%.2f\n\n",
        PEAK_START, PEAK_END, FEE_PEAK, FEE_NORMAL);

    while (1)
    {
        printf(WHITE "============== 主功能菜单 ==============\n" RESET);
        printf("1. 车辆入场登记\n");
        printf("2. 车辆离场结算\n");
        printf("3. 查看全场状态\n");
        printf("4. 根据车牌查询车辆\n");
        printf("5. 清空停车场\n");
        printf("6. 清空便道等候区\n");
        printf("0. 退出系统\n");
        printf("=======================================\n");
        printf("请输入功能编号：");

        while (scanf("%d", &choice) != 1)
        {
            clearInputBuf();
            printf(RED "输入非法，请输入数字编号：" RESET);
        }

        switch (choice)
        {
        case 1: CarArrive(); break;
        case 2: CarLeave();  break;
        case 3: ShowAllStatus(); break;
        case 4: SearchCar(); break;
        case 5: ClearPark(); break;
        case 6: ClearQueue(&waitQueue); break;
        case 0:
        {
            char confirm;
            printf(YELLOW "确定要退出系统并保存数据吗？(Y/N)：" RESET);
            scanf(" %c", &confirm);
            if (confirm == 'Y' || confirm == 'y')
            {
                SaveParkData();
                DestroyStack(&parkTop);
                DestroyQueue(&waitQueue);
                printf(GREEN "数据已保存，程序正常退出！\n" RESET);
                return 0;
            }
            else
                printf("已取消退出\n");
            break;
        }
        default:
            printf(RED "无效编号，请重新选择！\n" RESET);
        }
    }
    return 0;
}