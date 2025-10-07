#ifndef UTILS_H
#define UTILS_H

#include<sys/stat.h>// 用于目录操作
#include "def.h"

// 创建子句
Clause* createClause();
// 添加文字到子句
void addLiteralToClause(Clause* clause,Literal literal);
// 复制子句
Clause* copyClause(Clause* clause);
// 释放子句
void freeClause(Clause* clause);
// 复制CNF
CNF* copyCNF(CNF* cnf);
// 评估子句的真假状态 
bool evaluateClause(Clause* clause,int* assignment);
// 评估CNF公式的真假状态 
bool evaluateCNF(CNF* cnf,int* assignment);
// 保存结果到文件
void saveResult(const char* filename,SATResult result,int* assignment,int var_count,double time_used);


// 创建子句
Clause* createClause()
{
    Clause* clause=(Clause*)malloc(sizeof(Clause));
    clause->head=NULL;
    clause->tail=NULL;
    clause->length=0;
    return clause;
}

// 添加文字到子句
void addLiteralToClause(Clause* clause,Literal literal)
{
    ClauseNode* node=(ClauseNode*)malloc(sizeof(ClauseNode));
    node->literal=literal;
    node->next=NULL;
    
    if(clause->head==NULL)
	{
        clause->head=node;
        clause->tail=node;
    } 
	else
	{
        clause->tail->next=node;
        clause->tail=node;
    }
    clause->length++;
}

// 复制子句
Clause* copyClause(Clause* clause)
{
    Clause* newClause=createClause();
    ClauseNode* node=clause->head;
    while(node)
	{
        addLiteralToClause(newClause,node->literal);
        node=node->next;
    }
    return newClause;
}

// 释放子句
void freeClause(Clause* clause)
{
    if(!clause) return;
    
    ClauseNode* node=clause->head;
    while(node)
	{
        ClauseNode* next=node->next;
        free(node);
        node=next;
    }
    free(clause);
}

// 复制CNF
CNF* copyCNF(CNF* cnf)
{
    CNF* newCNF=(CNF*)malloc(sizeof(CNF));
    newCNF->var_count=cnf->var_count;
    newCNF->clause_count=cnf->clause_count;
    // 复制权重数组
    if(cnf->variableWeight)
	{
        newCNF->variableWeight=(int*)malloc((cnf->var_count+1)*sizeof(int));
        memcpy(newCNF->variableWeight,cnf->variableWeight,(cnf->var_count+1)*sizeof(int));
    }
	else newCNF->variableWeight=NULL;
    // 多分配10%的空间用于后续添加子句
    int extra_space=cnf->clause_count/10+1;
    newCNF->clauses=(Clause**)malloc((newCNF->clause_count+extra_space)*sizeof(Clause*));
    for(int i=0;i<newCNF->clause_count;i++)
	{
        if(cnf->clauses[i]) newCNF->clauses[i]=copyClause(cnf->clauses[i]);
        else newCNF->clauses[i]=NULL;
    }
    // 初始化额外空间
    for(int i=newCNF->clause_count;i<newCNF->clause_count+extra_space;i++) newCNF->clauses[i]=NULL;
    return newCNF;
}

// 评估子句的真假状态 
bool evaluateClause(Clause* clause, int* assignment)
{
    ClauseNode* node=clause->head;
    while(node)
	{
        int var=abs(node->literal);
        if((node->literal>0 && assignment[var]==1) || (node->literal<0 && assignment[var]==0)) return true;
        node=node->next;
    }
    return false;
}

// 评估CNF公式的真假状态 
bool evaluateCNF(CNF* cnf, int* assignment)
{
    for(int i=0;i<cnf->clause_count;i++)
	{
        if(cnf->clauses[i] && !evaluateClause(cnf->clauses[i],assignment)) return false;
    }
    return true;
}

//保存结果到文件 
void saveResult(const char* filename, SATResult result, int* assignment, int var_count, double time_used)
{
    //提取文件名（不含路径）
    const char* base_name=strrchr(filename,'/');
    if(!base_name) base_name=strrchr(filename,'\\');// Windows路径分隔符
    base_name=base_name ? base_name + 1 : filename;
    // 去除.cnf后缀
    char name_without_ext[256];
    strncpy(name_without_ext,base_name,sizeof(name_without_ext));
    char* dot=strrchr(name_without_ext, '.');
    if(dot && strcmp(dot,".cnf")==0) *dot='\0'; // 截断.cnf后缀
    //创建result目录（如果不存在）
    struct stat st={0};
    if(stat("result",&st)==-1) mkdir("result");
    //构建完整输出路径
    char res_path[256];
    snprintf(res_path,sizeof(res_path),"result/%s.res",name_without_ext);
    FILE* f = fopen(res_path,"w");
    if(!f)
	{
        printf("无法创建结果文件: %s\n",res_path);
        return;
    }
    //写入结果（保持原有格式）
    fprintf(f,"s %d\n", result==SAT ? 1 : (result==UNSAT ? 0 : -1));
    if(result==SAT)
	{
        fprintf(f,"v ");
        for(int i=1;i<=var_count;i++)
		{
            if(assignment[i]==1) fprintf(f,"%d ",i);
            else if (assignment[i]==0) fprintf(f,"-%d ",i);
        }
        fprintf(f,"\n");
    }
    fprintf(f,"t %.0f\n",time_used);
    fclose(f);
    printf("结果已保存到 %s\n",res_path);
}

#endif //UTILS_H
