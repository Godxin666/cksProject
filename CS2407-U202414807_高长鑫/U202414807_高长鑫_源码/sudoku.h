#ifndef SUDOKU_H
#define SUDOKU_H

#include "def.h"
#include "cnf_parser.h"
#include "dpll.h"
#include "utils.h"
#include <time.h>
#include <stdlib.h>

// 主游戏函数
void PlaySudoku();
// 初始化数独板
void initializeSudoku(SudokuBoard* board);
// 生成完整的合法数独
void generateCompleteSudoku(SudokuBoard* board);
// 随机打乱数组,帮助生成随机数独
void shuffleArray(int* array, int size);
// 生成数独格局 
void generateSudoku(SudokuBoard* board);
// 挖去指定数量的数字
void removeNumbers(SudokuBoard* board,int cellsToRemove);
// 计算数独的解的数量
int countSolutions(SudokuBoard* board,int row,int col);
// 检查数字在当前位置是否有效
bool isValid(SudokuBoard* board,int row,int col,int num);
// 解数独
bool solveSudoku(SudokuBoard* board,int row,int col);
// 打印数独板
void printSudoku(SudokuBoard* board);
// 将数独转化为CNF公式
void convertSudokuToCNF(SudokuBoard* board,CNF* cnf);
// 使用SAT求解器解数独
void solveSudokuWithSAT(SudokuBoard* board);
// 将SAT解填充回数独板
void fillSolution(SudokuBoard* board,int* assignment);
//启动自动求解模式的数独游戏
void PlaySudokuAuto();
//将SudokuContext结构体的所有成员初始化为零值，设置初始提示次数为3次
void initializeSudokuContext(SudokuContext* context);
//生成完整的数独解答，挖洞创建谜题，确保唯一解，并初始化游戏上下文的各种状态
void generateSudokuContext(SudokuContext* context);
//清屏并显示数独游戏的当前状态，包括模式、剩余提示次数和操作选项菜单
void displaySudokuGame(SudokuContext* context);
//获取并处理玩家的菜单选择，根据选择调用相应的功能函数
int getPlayerInput(SudokuContext* context);
//验证玩家在特定位置填写的单个数字是否正确
bool validateSingleNumber(SudokuContext* context,int row,int col,int value); 
//综合验证玩家的移动是否合法，包括检查原始提示数、位置是否已填写以及数字是否正确
bool validatePlayerMove(SudokuContext* context,int row,int col,int value);
//为玩家提供一个空白位置的正确答案，并更新棋盘显示
void provideHint(SudokuContext* context);
//将游戏从手动模式切换到自动模式
void switchToAutoSolve(SudokuContext* context);
// 删除指定位置的数字（不能删除原始提示数）
bool removeNumber(SudokuContext* context,int row,int col);
//检查数独棋盘是否所有位置都已填写（完成状态，不验证正确性）
bool isSudokuComplete(SudokuContext* context);
//比较当前棋盘与预计算解决方案，验证玩家填写是否完全正确
bool isSudokuValid(SudokuContext* context);
//将一个数独棋盘的内容完整复制到另一个数独棋盘
void copySudokuBoard(SudokuBoard* dest,SudokuBoard* src);
//使用SAT求解器计算当前数独谜题的解决方案，并保存到游戏上下文中
void calculateSolution(SudokuContext* context);

// 主游戏函数
void PlaySudoku()
{
    SudokuContext context;
    initializeSudokuContext(&context);
    context.mode=MODE_MANUAL_PLAY;
    context.state=STATE_PLAYING;
    
    printf("正在生成百分号数独...\n");
    generateSudokuContext(&context);
    // 使用SAT求解器预先计算解（基于原始格局）
    printf("正在使用SAT求解器计算解...\n");
    SudokuBoard temp;
    copySudokuBoard(&temp,&context.original);  // 使用原始格局而不是当前格局
    solveSudokuWithSAT(&temp);
    copySudokuBoard(&context.solution,&temp);
    printf("初始数独格局生成完毕！\n\n");
    // 直接显示初始数独格局
    printf("\n生成的百分号数独:\n");
    printSudoku(&context.current);
    // 然后进入游戏主循环
    while(context.state==STATE_PLAYING)
	{
        displaySudokuGame(&context);
        int result=getPlayerInput(&context);
        if(result==-1) break;//用户选择退出 
    }
}

// 初始化数独板
void initializeSudoku(SudokuBoard* board)
{
    for(int i=0;i<9;i++)
	{
        for(int j=0;j<9;j++) board->grid[i][j]=0;
    }
}

// 生成完整的合法数独
// 首先随机填充左上角3x3宫格，然后使用回溯法完成整个数独
void generateCompleteSudoku(SudokuBoard* board)
{
    // 初始化左上角3x3宫格，随机打乱1-9的数字填入
    int nums[9]={1,2,3,4,5,6,7,8,9};
    shuffleArray(nums,9);
    for(int i=0;i<3;i++)
	{
        for(int j=0;j<3;j++) board->grid[i][j]=nums[i*3+j];
    }
    // 使用回溯算法完成整个数独的填充
    solveSudoku(board,0,0);
}

// 随机打乱数组,帮助生成随机数独
void shuffleArray(int* array,int size)
{
    for(int i=size-1;i>0;i--)
	{
        int j=rand()%(i+1);
        int temp=array[i];
        array[i]=array[j];
        array[j]=temp;
    }
}

// 生成数独格局 
void generateSudoku(SudokuBoard* board)
{
    srand(time(NULL));
    // 生成完整的合法数独
    generateCompleteSudoku(board);
    // 使用挖洞法生成谜题
    removeNumbers(board,45); // 挖去45个数字，保留36个提示数
    // 确保唯一解
    while(countSolutions(board,0,0)!=1)
	{
        // 如果有多个解，增加一个提示数
        int row,col;
        do
		{
            row=rand()%9;
            col=rand()%9;
        }while(board->grid[row][col]!=0);
    }
}

// 挖去指定数量的数字
void removeNumbers(SudokuBoard* board,int cellsToRemove)
{
    int removed=0;
    while(removed<cellsToRemove)
	{
        int row=rand()%9;
        int col=rand()%9;
        if(board->grid[row][col]!=0)
		{
            int temp=board->grid[row][col];
            board->grid[row][col]=0;
            // 检查是否仍然有唯一解
            int solutions=countSolutions(board,0,0);
            if(solutions!=1) board->grid[row][col]=temp;// 恢复数字
            else removed++;
        }
    }
}

// 计算数独的解的数量
int countSolutions(SudokuBoard* board,int row,int col)
{
    if(row==9) return 1;
    if(board->grid[row][col]!= 0)
	{
        if (col==8) return countSolutions(board,row+1,0);
        else return countSolutions(board,row,col+1);
    }
    int count=0;
    for(int num=1;num<=9;num++)
	{
        if(isValid(board,row,col,num))
		{
            board->grid[row][col]=num;
            
            if(col==8) count+=countSolutions(board,row+1,0);
            else count+=countSolutions(board,row,col+1);
            
            if(count>1)
			{ // 提前终止，如果已经有多个解
                board->grid[row][col]=0;
                return count;
            }
            board->grid[row][col]=0;
        }
    }
    return count;
}

// 检查数字在当前位置是否有效
bool isValid(SudokuBoard* board,int row,int col,int num)
{
    // 检查行
    for(int j=0;j<9;j++)
	{
        if(board->grid[row][j]==num) return false;
	}
    // 检查列
    for(int i=0;i<9;i++)
	{
        if(board->grid[i][col]==num) return false;
    }
    // 检查3x3盒子
    int boxRow=row-row%3;
    int boxCol=col-col%3;
    for(int i=0;i<3;i++)
	{
        for(int j=0;j<3;j++)
		{
            if(board->grid[boxRow+i][boxCol+j]==num) return false;
        }
    }
    // 检查百分号数独的额外约束
    // 1. 检查撇对角线
    if(row+col==8)
	{ // 主对角线
        for(int i=0;i<9;i++)
		{
            for(int j=0;j<9;j++)
			{
                if(i+j==8 && board->grid[i][j]==num) return false;
            }
        }
    }
    // 2. 检查窗口约束
    // 上方窗口 (行2-4,列2-4)
    if(row>=1 && row<=3 && col>=1 && col<=3)
	{
        for(int i=1;i<=3;i++)
		{
            for(int j= 1;j<=3;j++)
			{
                if(board->grid[i][j]==num) return false;
            }
        }
    }
    // 下方窗口 (行6-8,列6-8)
    if(row>=5 && row<=7 && col>=5 && col<=7)
	{
        for(int i=5;i<=7;i++)
		{
            for(int j=5;j<=7;j++)
			{
                if(board->grid[i][j]==num) return false;
            }
        }
    }
    return true;
}

// 初始化游戏上下文
void initializeSudokuContext(SudokuContext* context)
{
    memset(context,0,sizeof(SudokuContext));
    context->hints_remaining=3; // 初始提供3次提示机会
}

//生成完整的数独解答，挖洞创建谜题，确保唯一解，并初始化游戏上下文的各种状态
void generateSudokuContext(SudokuContext* context)
{
    // 先生成完整的数独
    SudokuBoard complete;
    initializeSudoku(&complete);
    generateCompleteSudoku(&complete);
    // 复制到当前状态和原始状态
    copySudokuBoard(&context->current,&complete);
    copySudokuBoard(&context->original,&complete);
    copySudokuBoard(&context->solution,&complete);
    // 挖洞生成谜题
    removeNumbers(&context->current,45);
    // 确保唯一解
    while(countSolutions(&context->current,0,0) != 1)
	{
        int row,col;
        do {
            row=rand()%9;
            col=rand()%9;
        }while(context->current.grid[row][col]!=0);
        context->current.grid[row][col]=context->solution.grid[row][col];
    }
    // 更新 original 棋盘，只保留挖洞后的提示数
    for(int i=0;i<9;i++)
	{
        for(int j=0;j<9;j++)
		{
            // 如果当前棋盘某个位置是0（被挖掉的），那么original对应位置也应该是0
            if(context->current.grid[i][j]==0) context->original.grid[i][j]=0;
        }
    }
}

// 自动求解模式
void PlaySudokuAuto()
{
    SudokuContext context;
    initializeSudokuContext(&context);
    context.mode=MODE_AUTO_SOLVE;

    printf("正在生成百分号数独...\n");
    generateSudokuContext(&context);
    
    printf("\n生成的百分号数独:\n");
    printSudoku(&context.current);
    
    printf("\n正在求解数独...\n");
    switchToAutoSolve(&context);
    
    printf("\n数独解:\n");
    printSudoku(&context.current);
    printf("\n按任意键返回主菜单...\n");
    getchar(); getchar();
}

// 显示游戏界面
void displaySudokuGame(SudokuContext* context)
{
    system("cls");
    printf("======= 百分号数独游戏 =======\n");
    printf("提示剩余: %d次\n",context->hints_remaining);
    printf("\n");
    // 显示当前数独棋盘
    printf("当前数独:\n");
    printSudoku(&context->current);
    printf("\n操作选项:\n");
    printf("1. 填写数字\n");
    printf("2. 删除数字\n");
    printf("3. 验证答案\n");
    printf("4. 获取提示\n");
    printf("5. 自动求解\n");
    printf("6. 重新开始\n");
    printf("0. 退出游戏\n");
    printf("请选择操作: ");
}

// 获取玩家输入
int getPlayerInput(SudokuContext* context)
{
    int choice;
    scanf("%d",&choice);
    switch(choice)
	{
        case 1:
		{ // 填写数字
            int row,col,value;
            printf("请输入行号(1-9), 列号(1-9), 数字(1-9), 用空格分隔: ");
            scanf("%d %d %d", &row, &col, &value);
            if(row<1 || row>9 || col<1 || col>9 || value<1 || value>9)
			{
                printf("输入无效！\n");
                getchar();getchar();
                return 0;
            }
            // 检查是否是原始提示数
            if(context->original.grid[row-1][col-1]!=0)
			{
                printf("该位置是原始提示数，不能修改！\n");
                getchar();getchar();
                return 0;
            }
            // 直接填写数字，不进行即时验证
            context->current.grid[row-1][col-1]=value;
            printf("已填写数字 %d 到位置(%d,%d)\n",value,row,col);
            // 重新打印棋盘以显示新填入的数字
            printf("\n当前数独:\n");
            printSudoku(&context->current);
            getchar();getchar();
            return 1;
        }
        case 2:
		{ // 删除数字
            int row, col;
            printf("请输入要删除的行号(1-9), 列号(1-9), 用空格分隔: ");
            scanf("%d %d", &row, &col);
            if(row<1 || row>9 || col<1 || col>9)
			{
                printf("输入无效！\n");
                getchar();getchar();
                return 0;
            }
            if(removeNumber(context, row-1, col-1))
			{
                printf("已删除位置(%d,%d)的数字\n",row,col);
                // 重新打印棋盘
                printf("\n当前数独:\n");
                printSudoku(&context->current);
            }
            getchar();getchar();
            return 2;
        }
        case 3:
		{ // 验证答案
            if(isSudokuComplete(context))
			{
                if(isSudokuValid(context))
				{
                    printf("恭喜！你成功完成了数独！\n");
                    context->state=STATE_COMPLETED;
                }
				else printf("抱歉，解答有错误，请继续尝试。\n");
            }
			else printf("数独尚未完成，请继续填写。\n");
            getchar();getchar();
            return 3;
        }
        case 4: // 获取提示
            provideHint(context);
            // 获取提示后也重新打印棋盘
            printf("\n当前数独:\n");
            printSudoku(&context->current);
            getchar();getchar();
            return 4;
            
        case 5: // 自动求解
            switchToAutoSolve(context);
            return 5;
        case 6: // 重新开始
            copySudokuBoard(&context->current,&context->original);
            printf("游戏已重置！\n");
            // 重新开始后打印棋盘
            printf("\n当前数独:\n");
            printSudoku(&context->current);
            getchar(); getchar();
            return 6;
        case 0: // 退出游戏 
            return -1;
        default:
            printf("无效的选择！\n");
            getchar();getchar();
            return 0;
    }
}

//验证玩家在特定位置填写的单个数字是否正确
bool validateSingleNumber(SudokuContext* context,int row,int col,int value)
{
    return value==context->solution.grid[row][col];
}

bool validatePlayerMove(SudokuContext* context,int row,int col,int value)
{
    // 首先检查是否是原始提示数
    if(context->original.grid[row][col]!=0)
	{
        printf("该位置是原始提示数，不能修改！\n");
        return false;
    }
    // 检查该位置是否已经被填写过
    if(context->current.grid[row][col]!=0)
	{
        printf("该位置已经被填写过了！\n");
        return false;
    }
    // 然后验证数字是否正确（使用预先计算的解）
    return value==context->solution.grid[row][col];
}

// 提供提示
void provideHint(SudokuContext* context)
{
    if(context->hints_remaining<=0)
	{
        printf("提示次数已用完！\n");
        getchar();
        return;
    }
    // 找一个空位置（确保是真正空白的）
    for(int i=0;i<9;i++)
	{
        for(int j=0;j<9;j++)
		{
            // 检查是否是空白且不是原始提示数
            if(context->current.grid[i][j]==0 && context->original.grid[i][j]==0)
			{
                context->current.grid[i][j]=context->solution.grid[i][j];
                context->hints_remaining--;
                printf("提示：位置(%d,%d)应该是%d\n",i+1,j+1,context->solution.grid[i][j]);
                return;
            }
        }
    }
    printf("数独已经完成了！\n");
    getchar();
}

bool removeNumber(SudokuContext* context,int row,int col)
{
    // 检查是否是原始提示数
    if(context->original.grid[row][col]!=0)
	{
        printf("该位置是原始提示数，不能删除！\n");
        return false;
    }
    // 检查该位置是否已经被填写
    if (context->current.grid[row][col]==0)
	{
        printf("该位置已经是空白！\n");
        return false;
    }
    // 删除数字
    context->current.grid[row][col]=0;
    return true;
}

void switchToAutoSolve(SudokuContext* context)
{
    printf("正在使用SAT求解器自动求解...\n");
    // 关键：基于原始数独格局求解，而不是用户修改后的格局
    SudokuBoard temp;
    copySudokuBoard(&temp,&context->original);  // 使用原始格局而不是当前格局
    solveSudokuWithSAT(&temp);  // 使用SAT求解器
    // 将求解结果复制到当前状态
    copySudokuBoard(&context->current,&temp);
    context->state=STATE_GAVE_UP;
    context->mode=MODE_AUTO_SOLVE;
    printf("自动求解完成！\n");
    // 显示最终结果
    printf("\n最终解:\n");
    printSudoku(&context->current);
    printf("\n按任意键继续...\n");
    getchar(); getchar();
}

// 检查数独是否完成
bool isSudokuComplete(SudokuContext* context)
{
    for(int i=0;i<9;i++)
	{
        for(int j=0;j<9;j++)
		{
            // 检查所有位置都有数字（包括原始提示数和用户填写的）
            if(context->current.grid[i][j]==0) return false;
        }
    }
    return true;
}

// 检查数独是否有效
bool isSudokuValid(SudokuContext* context)
{
    for(int i=0;i<9;i++)
	{
        for(int j=0;j<9;j++)
		{
            if(context->current.grid[i][j]!=context->solution.grid[i][j]) return false;
        }
    }
    return true;
}

// 复制数独板
void copySudokuBoard(SudokuBoard* dest,SudokuBoard* src)
{
    memcpy(dest,src,sizeof(SudokuBoard));
}

//使用SAT求解器计算当前数独谜题的解决方案，并保存到游戏上下文中
void calculateSolution(SudokuContext* context)
{
    // 使用SAT求解器计算解（基于原始格局）
    SudokuBoard temp;
    copySudokuBoard(&temp, &context->original);  // 使用原始格局
    solveSudokuWithSAT(&temp);  // 使用SAT求解器
    copySudokuBoard(&context->solution, &temp);
}

// 解数独
bool solveSudoku(SudokuBoard* board,int row,int col)
{
    if(row==9) return true;
    if(col==9) return solveSudoku(board,row+1,0);
    if(board->grid[row][col]!=0) return solveSudoku(board,row,col+1);
    for(int num=1;num<=9;num++)
	{
        if(isValid(board,row,col,num))
		{
            board->grid[row][col]=num;
            if(solveSudoku(board,row,col+1)) return true;
            board->grid[row][col]=0;
        }
    }
    return false;
}

// 打印数独板
void printSudoku(SudokuBoard* board)
{
    printf("+-------+-------+-------+\n");
    for(int i=0;i<9;i++)
	{
        printf("| ");
        for(int j=0;j<9;j++)
		{
            if(board->grid[i][j]==0) printf(". ");
            else printf("%d ",board->grid[i][j]);
            if(j==2 || j==5) printf("| ");
        }
        printf("|\n");
        if (i==2 || i==5) printf("+-------+-------+-------+\n");
    }
    printf("+-------+-------+-------+\n");
}

// 将数独转化为CNF公式
void convertSudokuToCNF(SudokuBoard* board,CNF* cnf)
{
    // 初始化CNF - 修复变量数量计算
    cnf->var_count=9*9*9; // 9行x9列x9数字=729个变量
    cnf->clause_count=0;
    // 预分配足够的空间（估计大约需要20000个子句）
    int max_clauses=30000;
    cnf->clauses=(Clause**)malloc(max_clauses*sizeof(Clause*));
    if(!cnf->clauses)
	{
        printf("内存分配失败！\n");
        return;
    }
    // 初始化权重数组
    cnf->variableWeight=(int*)calloc(cnf->var_count+1,sizeof(int));
    if(!cnf->variableWeight)
	{
        printf("权重数组内存分配失败！\n");
        free(cnf->clauses);
        return;
    }
    // 1. 每个单元格至少有一个数字
    for(int i=1;i<=9;i++)
	{
        for(int j=1;j<=9;j++)
		{
            Clause* clause=createClause();
            for(int n=1;n<=9;n++)
			{
                int var=(i-1)*81+(j-1)*9+n;
                addLiteralToClause(clause,var);
                // 更新权重
                if(var<=cnf->var_count) cnf->variableWeight[var]++;
            }
            if(cnf->clause_count<max_clauses) cnf->clauses[cnf->clause_count++]=clause;
            else freeClause(clause);
        }
    }
    // 2. 每个单元格至多有一个数字
    for(int i=1;i<=9;i++)
	{
        for(int j=1;j<=9;j++)
		{
            for(int n1=1;n1<=9;n1++)
			{
                for(int n2=n1+1;n2<=9;n2++)
				{
                    Clause* clause=createClause();
                    int var1=(i-1)*81+(j-1)*9+n1;
                    int var2=(i-1)*81+(j-1)*9+n2;
                    addLiteralToClause(clause,-var1);
                    addLiteralToClause(clause,-var2);
                    // 更新权重
                    if(var1<=cnf->var_count) cnf->variableWeight[var1]++;
                    if(var2<=cnf->var_count) cnf->variableWeight[var2]++;
                    if (cnf->clause_count<max_clauses) cnf->clauses[cnf->clause_count++]=clause;
					else freeClause(clause);
                }
            }
        }
    }
    // 3. 行约束：每行包含1-9每个数字
    for(int i=1;i<=9;i++)
	{
        for(int n=1;n<=9;n++)
		{
            // 每行至少有一个n
            Clause* clause=createClause();
            for(int j=1;j<=9;j++)
			{
                int var=(i-1)*81+(j-1)*9+n;
                addLiteralToClause(clause,var);
                if(var<=cnf->var_count) cnf->variableWeight[var]++;
            }
            if(cnf->clause_count<max_clauses) cnf->clauses[cnf->clause_count++]=clause;
            else freeClause(clause);
            // 每行中每个数字只能出现一次
            for(int j1=1;j1<=9;j1++)
			{
                for(int j2=j1+1;j2<=9;j2++)
				{
                    Clause* clause=createClause();
                    int var1=(i-1)*81+(j1-1)*9+n;
                    int var2=(i-1)*81+(j2-1)*9+n;
                    addLiteralToClause(clause,-var1);
                    addLiteralToClause(clause,-var2);
                    if(var1<=cnf->var_count) cnf->variableWeight[var1]++;
                    if(var2<=cnf->var_count) cnf->variableWeight[var2]++;
                    if(cnf->clause_count < max_clauses) cnf->clauses[cnf->clause_count++]=clause;
					else freeClause(clause);
                }
            }
        }
    }
    // 4. 列约束：每列包含1-9每个数字
    for(int j=1;j<=9;j++)
	{
        for(int n=1;n<=9;n++)
		{
            // 每列至少有一个n
            Clause* clause=createClause();
            for(int i=1;i<=9;i++)
			{
                int var=(i-1)*81+(j-1)*9+n;
                addLiteralToClause(clause, var);
                if(var<=cnf->var_count) cnf->variableWeight[var]++;
            }
            if(cnf->clause_count < max_clauses) cnf->clauses[cnf->clause_count++]=clause;
            else freeClause(clause);
            // 每列中每个数字只能出现一次
            for(int i1=1;i1<=9;i1++)
			{
                for(int i2= i1+1;i2<=9;i2++)
				{
                    Clause* clause=createClause();
                    int var1=(i1-1)*81+(j-1)*9+n;
                    int var2=(i2-1)*81+(j-1)*9+n;
                    addLiteralToClause(clause,-var1);
                    addLiteralToClause(clause,-var2);
                    if(var1<=cnf->var_count) cnf->variableWeight[var1]++;
                    if(var2<=cnf->var_count) cnf->variableWeight[var2]++;
                    if(cnf->clause_count<max_clauses) cnf->clauses[cnf->clause_count++]=clause;
					else freeClause(clause);
                }
            }
        }
    }
    // 5. 3x3盒子约束
    for(int boxRow=0;boxRow<3;boxRow++)
	{
        for(int boxCol=0;boxCol<3;boxCol++)
		{
            for(int n=1; n<=9;n++)
			{
                // 每个盒子至少有一个n
                Clause* clause=createClause();
                for(int i=1;i<=3;i++)
				{
                    for(int j=1;j<=3; j++)
					{
                        int var=(boxRow*3+i-1)*81+(boxCol*3+j-1)*9+n;
                        addLiteralToClause(clause,var);
                        if(var<=cnf->var_count) cnf->variableWeight[var]++;
                    }
                }
                if(cnf->clause_count<max_clauses) cnf->clauses[cnf->clause_count++]=clause;
        		else freeClause(clause);
            }
        }
    }
    // 6. 百分号数独的额外约束
    // 6.1 撇对角线约束 (i+j=10)
    for(int n=1;n<=9;n++)
	{
        // 撇对角线至少有一个n
        Clause* clause=createClause();
        for(int i=1;i<=9;i++)
		{
            int j=10-i;
            if (j>=1 && j<=9)
			{
                int var=(i-1)*81+(j-1)*9+n;
                addLiteralToClause(clause,var);
                if(var<=cnf->var_count) cnf->variableWeight[var]++;
            }
        }
        if (cnf->clause_count<max_clauses) cnf->clauses[cnf->clause_count++]=clause;
        else freeClause(clause);
    }
    // 7. 添加已知数字的约束
    for(int i=0;i<9;i++)
	{
        for(int j=0;j<9;j++)
		{
            if(board->grid[i][j]!=0)
			{
                int n=board->grid[i][j];
                int var=i*81+j*9+n;
                Clause* clause=createClause();
                addLiteralToClause(clause,var);
                cnf->clauses[cnf->clause_count++]=clause;
            }
        }
    }
}

// 使用SAT求解器解数独
void solveSudokuWithSAT(SudokuBoard* board)
{
    // 创建CNF公式
    CNF* cnf=(CNF*)malloc(sizeof(CNF));
    if (!cnf) return;
    convertSudokuToCNF(board,cnf);
    if(cnf->var_count==0 || cnf->clause_count==0)
	{
        freeCNF(cnf);
        return;
    }
    // 初始化赋值数组（索引从1开始）
    int* assignment=(int*)malloc((cnf->var_count+1)*sizeof(int));
    if(!assignment)
	{
        freeCNF(cnf);
        return;
    }
    for(int i=0;i<=cnf->var_count;i++) assignment[i]=-1;
    // 使用优化策略1（选择最频繁的变量） 
    VariableSelectionStrategy strategy=MOST_FREQUENT;
    SATResult result;
    result=DPLL_solver(cnf,assignment,strategy);
    //填充解 
    if(result==SAT) fillSolution(board, assignment);
    // 释放内存
    freeCNF(cnf);
    free(assignment);
}

// 将SAT解填充回数独板
void fillSolution(SudokuBoard* board,int* assignment)
{
    for(int i=0;i<9;i++)
	{
        for(int j=0;j<9;j++)
		{
            if(board->grid[i][j]==0)
			{
                for(int n=1;n<=9;n++)
				{
                    int var=i*81+j*9+n;
                    if(var>0 && var<=729 && assignment[var]==1)
					{
                        board->grid[i][j]=n;
                        break;
                    }
                }
            }
        }
    }
}

#endif // SUDOKU_H
