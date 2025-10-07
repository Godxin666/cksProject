#ifndef DEF_H
#define DEF_H

#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<stdbool.h>
#include<time.h>

// 文字定义：正数表示正文字，负数表示对应的负文字
typedef int Literal;
//子句结构（链表节点）
typedef struct ClauseNode{
	Literal literal;
	struct ClauseNode *next;
}ClauseNode;
//子句链表
typedef struct Clause{
	ClauseNode *head;
	ClauseNode *tail;
	int length;//子句长度 
}Clause;

//CNF公式结构
typedef struct CNF{
	Clause** clauses;//子句数组 
	int clause_count;//子句数量
	int var_count;//文字总数 
	int* variableWeight; // 变元权重数组，索引从1到var_count
}CNF;
// 求解结果
typedef enum{
    SAT,    // 满足 
    UNSAT,  //不满足 
    UNKNOWN //未知 
}SATResult;
//数独棋盘
typedef struct SudokuBoard{
	int grid[9][9];
}SudokuBoard;
// 变元选择策略
typedef enum {
    FIRST_VARIABLE,          // 选择第一个未赋值的变量
    MOST_FREQUENT,           // 选择出现最频繁的变量
    HIGHEST_WEIGHT,          // 选择权重最大的变元(不区分正负)
}VariableSelectionStrategy;
// 游戏模式
typedef enum {
    MODE_AUTO_SOLVE,    // 自动求解模式
    MODE_MANUAL_PLAY    // 手动填写模式
} GameMode;
// 游戏状态
typedef enum {
    STATE_PLAYING,      // 游戏中
    STATE_COMPLETED,    // 已完成
    STATE_GAVE_UP       // 放弃并自动求解
}GameState;
// 数独游戏上下文
typedef struct SudokuContext {
    SudokuBoard original;   // 原始数独格局
    SudokuBoard current;    // 当前游戏状态
    SudokuBoard solution;   // 完整解（用于验证）
    GameMode mode;          // 游戏模式
    GameState state;        // 游戏状态
    int hints_remaining;    // 剩余提示次数
}SudokuContext; 

#endif //DEF_H
