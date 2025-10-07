#ifndef DPLL_H
#define DPLL_H

#include "def.h"
#include "utils.h"
#include <limits.h>

static clock_t solver_start_time;
#define TIMEOUT_MS 600000  // 规定时间内未完成判定为超时 

//单子句传播
bool unitPropagate(CNF* cnf,int* assignment);
//纯文字消除
void pureLiteralElimination(CNF* cnf,int* assignment);
// 选择分裂变量（根据策略）
int chooseSplitVariableByStrategy(CNF* cnf, int* assignment,VariableSelectionStrategy strategy);
// 检查CNF是否为空
bool isCNFEmpty(CNF* cnf);
//检查CNF是否包含空子句
bool hasEmptyClause(CNF* cnf);
// 统一的DPLL求解函数
SATResult DPLL_solver(CNF* cnf, int* assignment,VariableSelectionStrategy strategy);
// 基本DPLL算法（包装函数）
SATResult DPLL(CNF* cnf, int* assignment);
// 优化后的DPLL算法（包装函数）
SATResult DPLL_optimized(CNF* cnf,int* assignment);
// 优化DPLL算法2（包装函数）
SATResult DPLL_optimized2(CNF* cnf,int* assignment);
// 优化DPLL算法3（包装函数）
SATResult DPLL_optimized3(CNF* cnf,int* assignment); 
// 求解SAT问题
void SovleSAT();

//单子句传播
bool unitPropagate(CNF* cnf,int* assignment)
{
    bool changed=true;
    while(changed)
	{
        changed=false;
        for (int i=0;i<cnf->clause_count;i++)
		{
            Clause* clause=cnf->clauses[i];
            if(!clause) continue;
            
            if(clause->length==1)
			{
                //单子句
                Literal unit=clause->head->literal;
                int var=abs(unit);
                bool value=(unit>0);
                //检查冲突
                if(assignment[var]!=-1 && assignment[var]!=value) return false; // 冲突
                //赋值
                assignment[var]=value;
                changed=true;
                //简化CNF
                for(int j=0;j<cnf->clause_count;j++)
				{
                    Clause* c=cnf->clauses[j];
                    if(!c) continue;
                    ClauseNode* prev=NULL;
                    ClauseNode* curr=c->head;
                    bool satisfied=false;
                    while(curr)
					{
                        if(abs(curr->literal)==var)
						{
                            if((curr->literal>0 && value) || (curr->literal<0 && !value))
							{
                                //子句满足
                                satisfied=true;
                                break;
                            }
							else
							{
                                //删除文字
                                if(prev) prev->next=curr->next;
                                else c->head=curr->next;
                                if(c->tail==curr) c->tail=prev;
                                ClauseNode* toDelete=curr;
                                curr=curr->next;
                                free(toDelete);
                                c->length--;
                                continue;
                            }
                        }
                        prev=curr;
                        curr=curr->next;
                    }
                    if(satisfied)
					{
                        //删除整个子句
                        freeClause(c);
                        cnf->clauses[j]=NULL;
                    }
                }
            }
        }
    }
    return true;
}

//纯文字消除
void pureLiteralElimination(CNF* cnf, int* assignment)
{
    int* literalCount=(int*)calloc((cnf->var_count+1)*2,sizeof(int));
    //统计文字出现次数
    for(int i=0;i<cnf->clause_count;i++)
	{
        Clause* clause=cnf->clauses[i];
        if(!clause) continue;
        ClauseNode* node=clause->head;
        while(node)
		{
            Literal lit=node->literal;
            int index=(lit>0) ? (lit*2) : (-lit*2+1);
            literalCount[index]++;
            node=node->next;
        }
    }
    //处理纯文字
    for(int var=1;var<=cnf->var_count;var++)
	{
        int posIndex=var*2;
        int negIndex=var*2+1;
        if(literalCount[posIndex]>0 && literalCount[negIndex]==0)
		{
            //正文字是纯文字
            assignment[var]=1;
            // 删除包含该正文字的子句
            for(int i=0;i<cnf->clause_count;i++)
			{
                Clause* clause=cnf->clauses[i];
                if(!clause) continue;
                ClauseNode* node=clause->head;
                while(node)
				{
                    if(node->literal==var)
					{
                        freeClause(clause);
                        cnf->clauses[i]=NULL;
                        break;
                    }
                    node=node->next;
                }
            }
        }
		else if(literalCount[negIndex]>0 && literalCount[posIndex]==0)
		{
            // 负文字是纯文字
            assignment[var]=0;
            //删除包含该负文字的子句
            for(int i=0;i<cnf->clause_count;i++)
			{
                Clause* clause=cnf->clauses[i];
                if(!clause) continue;
                ClauseNode* node=clause->head;
                while(node)
				{
                    if(node->literal==-var)
					{
                        freeClause(clause);
                        cnf->clauses[i]=NULL;
                        break;
                    }
                    node=node->next;
                }
            }
        }
    }
    free(literalCount);
}

// 选择分裂变量（根据策略）
int chooseSplitVariableByStrategy(CNF* cnf,int* assignment,VariableSelectionStrategy strategy)
{
    switch(strategy)
	{
        case FIRST_VARIABLE:
        {
            // 选择第一个未赋值的变量
            for(int var=1;var<=cnf->var_count;var++)
			{
                if(assignment[var]==-1) return var;
            }
            return 0;
    	}
        case MOST_FREQUENT:
            // 选择出现最频繁的未赋值变量
        {
            int* varCount=(int*)calloc(cnf->var_count+1,sizeof(int));
            // 统计变量出现次数
            for(int i=0;i<cnf->clause_count; i++)
			{
                Clause* clause=cnf->clauses[i];
                if(!clause) continue;
                ClauseNode* node=clause->head;
                while(node)
				{
                    int var=abs(node->literal);
                    if(assignment[var]==-1) varCount[var]++;
                    node=node->next;
                }
            }
            // 选择出现最频繁的未赋值变量
            int maxVar=0;
            int maxCount=-1;
            for (int var=1;var<=cnf->var_count;var++)
			{
                if (assignment[var]==-1 && varCount[var]>maxCount)
				{
                    maxCount=varCount[var];
                    maxVar=var;
                }
            }
            free(varCount);
            return maxVar;
        }
        case HIGHEST_WEIGHT:
        {
            // 选择权重最大的变元
            if(!cnf->variableWeight) return chooseSplitVariableByStrategy(cnf,assignment,FIRST_VARIABLE);
            {
                int maxVar=0;
                int maxWeight=-1;
                for(int var=1;var<=cnf->var_count;var++)
				{
                    if(assignment[var]==-1 && cnf->variableWeight[var]>maxWeight)
					{
                        maxWeight=cnf->variableWeight[var];
                        maxVar=var;
                    }
                }
                return maxVar;
            }
    	}
        default:
            return chooseSplitVariableByStrategy(cnf,assignment,FIRST_VARIABLE);
    }
}

//检查CNF是否为空
bool isCNFEmpty(CNF* cnf)
{
    for(int i=0;i<cnf->clause_count;i++)
	{
        if(cnf->clauses[i]) return false;
	}
    return true;
}

//检查CNF是否包含空子句
bool hasEmptyClause(CNF* cnf)
{
    for(int i=0;i<cnf->clause_count;i++)
	{
        if(cnf->clauses[i] && cnf->clauses[i]->length==0) return true;
    }
    return false;
}

// 统一的DPLL求解函数
SATResult DPLL_solver(CNF* cnf,int* assignment,VariableSelectionStrategy strategy)
{
    // 超时检测
    static clock_t start_time=0;
    if(start_time==0) start_time=clock();
    if((clock()-solver_start_time)*1000/CLOCKS_PER_SEC>TIMEOUT_MS)
	{
        printf("求解超时！\n");
        return UNKNOWN;
    }
    // 单子句传播
    if(!unitPropagate(cnf,assignment)) return UNSAT;
    // 纯文字消除
    pureLiteralElimination(cnf,assignment);
    // 检查结果
    if(isCNFEmpty(cnf)) return SAT;
    if(hasEmptyClause(cnf)) return UNSAT;
    // 选择分裂变量（根据策略）
    int splitVar=chooseSplitVariableByStrategy(cnf,assignment,strategy);
    if(splitVar==0) return SAT;
    // 复制CNF和assignment
    CNF* cnfCopy=copyCNF(cnf);
    int* assignmentCopy=(int*)malloc((cnf->var_count+1)*sizeof(int));
    memcpy(assignmentCopy,assignment,(cnf->var_count+1)*sizeof(int));
    // 尝试赋值为真
    assignmentCopy[splitVar]=1;
    Clause* unitClause=createClause();
    addLiteralToClause(unitClause,splitVar);
    cnfCopy->clauses[cnfCopy->clause_count++]=unitClause;
    
    SATResult result=DPLL_solver(cnfCopy,assignmentCopy,strategy);
    if(result==SAT)
	{
        memcpy(assignment,assignmentCopy,(cnf->var_count+1)*sizeof(int));
        freeCNF(cnfCopy);
        free(assignmentCopy);
        return SAT;
    }
    // 尝试赋值为假
    freeCNF(cnfCopy);
    free(assignmentCopy);
    
    cnfCopy=copyCNF(cnf);
    assignmentCopy=(int*)malloc((cnf->var_count+1)*sizeof(int));
    memcpy(assignmentCopy,assignment,(cnf->var_count+1)*sizeof(int));
    
    assignmentCopy[splitVar]=0;
    unitClause=createClause();
    addLiteralToClause(unitClause,-splitVar);
    cnfCopy->clauses[cnfCopy->clause_count++]=unitClause;
    
    result=DPLL_solver(cnfCopy,assignmentCopy,strategy);
    if(result==SAT) memcpy(assignment, assignmentCopy,(cnf->var_count+1)*sizeof(int));
    
    freeCNF(cnfCopy);
    free(assignmentCopy);
    return result;
}

void SovleSAT()
{
    char filename[256];
    printf("请输入CNF文件名: ");
    scanf("%s", filename);
    // 解析CNF文件
    printf("正在解析CNF文件...\n");
    CNF* cnf = parseCNFFile(filename);
    if (!cnf) {
        printf("解析CNF文件失败\n");
        getchar(); getchar();
        return;
    }
    // 验证解析
    printf("\n解析验证:\n");
    validateParsing(cnf);
    // 初始化赋值
    int* assignment=(int*)malloc((cnf->var_count+1)*sizeof(int));
    if(!assignment)
	{
        printf("内存分配失败\n");
        freeCNF(cnf);
        return;
    }
    for(int i=0;i<=cnf->var_count;i++) assignment[i]=-1;
    // 选择求解方式
    printf("\n选择求解方式:\n");
    printf("1. 基本DPLL算法（第一个变量）\n");
    printf("2. 优化DPLL算法（最频繁变量）\n");
    printf("3. 优化DPLL算法2（权重最大）\n");
    printf("请选择(1-3): ");
    int choice;
    scanf("%d",&choice);
    VariableSelectionStrategy strategy;
    switch(choice)
	{
        case 1:strategy=FIRST_VARIABLE;break;
        case 2:strategy=MOST_FREQUENT;break;
        case 3:strategy=HIGHEST_WEIGHT;break;
        default:
            printf("无效的选择，默认使用基本DPLL算法\n");
            strategy=FIRST_VARIABLE;
            break;
    }
    clock_t start,end;
    SATResult result;
    printf("\n开始求解...\n");
    solver_start_time=clock();
    start=clock();
    result=DPLL_solver(cnf,assignment,strategy);
    end=clock();
    double time_used=((double)(end - start))*1000/CLOCKS_PER_SEC;
    // 输出结果
    printf("\n求解完成!\n");
    printf("求解结果: ");
    if(result==SAT)
	{
        printf("可满足(SAT)\n");
        printf("赋值序列:\nv ");
        for(int i=1;i<=cnf->var_count;i++) printf("%s%d ", assignment[i] ? "" : "-", i);
        printf("\n");
    }
	else if(result==UNSAT) printf("不可满足(UNSAT)\n");
    else printf("未知\n");
    printf("求解时间: %.0f 毫秒\n",time_used);
    // 保存结果
    saveResult(filename,result,assignment,cnf->var_count,time_used);
    // 释放内存
    freeCNF(cnf);
    free(assignment);
    printf("按任意键返回主菜单...\n");
    getchar(); // 清除输入缓冲区
    getchar(); // 等待用户按键
}

#endif //DPLL_H
