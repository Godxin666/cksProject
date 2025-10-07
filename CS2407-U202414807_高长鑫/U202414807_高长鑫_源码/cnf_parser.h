#ifndef CNF_PARSER_H
#define CNF_PARSER_H

#include "def.h"
#include "utils.h"

// 解析CNF文件
CNF* parseCNFFile(const char* filename);
// 释放CNF内存
void freeCNF(CNF* cnf);
// 验证解析结果
void validateParsing(CNF* cnf);
// 打印子句
void printClause(Clause* clause);


// 解析CNF文件
CNF* parseCNFFile(const char* filename)
{
    FILE* file=fopen(filename, "r");
    if(!file)
	{
        printf("无法打开文件: %s\n",filename);
        return NULL;
    }
    CNF* cnf=(CNF*)malloc(sizeof(CNF));
    cnf->clause_count=0;
    cnf->var_count=0;
    cnf->clauses=NULL;
    cnf->variableWeight=NULL; // 初始化权重数组为NULL

    char line[5096];
    while(fgets(line,sizeof(line),file))
	{
        if(line[0]=='c') continue;  // 跳过注释行
    	else if(line[0]=='p')
		{
            // 解析问题行
            char format[10];
            int total_clauses;
            sscanf(line,"p %s %d %d",format,&cnf->var_count,&total_clauses);
            // 分配权重数组内存
            cnf->variableWeight=(int*)calloc(cnf->var_count+1,sizeof(int));
            if(strcmp(format,"cnf")!=0)
			{
                printf("错误: 文件格式不是CNFCNF\n");
                fclose(file);
                freeCNF(cnf);
                return NULL;
            }
            cnf->clause_count=0;
            cnf->clauses=(Clause**)malloc(total_clauses*sizeof(Clause*));
        }
		else
		{
          	//解析子句
            Clause* clause=createClause();
            Literal literal;
            char* token=strtok(line," ");
            while(token!=NULL)
			{
                sscanf(token,"%d",&literal);
                if(literal == 0) break;
                addLiteralToClause(clause, literal);
                //更新权重
                int var=abs(literal);
                if(var<=cnf->var_count) cnf->variableWeight[var]++;
                token=strtok(NULL," ");
            }
            cnf->clauses[cnf->clause_count++]=clause;
        }
    }
    fclose(file);
    return cnf;
}

// 释放CNF内存
void freeCNF(CNF* cnf)
{
    if(!cnf) return;
    // 释放子句
    for(int i=0;i<cnf->clause_count;i++)
	{
        if(cnf->clauses[i]) freeClause(cnf->clauses[i]);
    }
    free(cnf->clauses);
    // 释放权重数组
    if(cnf->variableWeight) free(cnf->variableWeight);
    free(cnf);
}

// 验证解析结果
void validateParsing(CNF* cnf)
{
    if(!cnf)
	{
        printf("CNF公式为空\n");
        return;
    }
    printf("变量数量: %d\n", cnf->var_count);
    printf("子句数量: %d\n", cnf->clause_count);
    printf("子句内容(前5条):\n");
    // 限制只输出前5条子句，避免过多输出
    int display_count=(cnf->clause_count>5) ? 5 : cnf->clause_count;
    for(int i=0;i<display_count;i++)
	{
        printf("子句 %d: ",i+1);
        printClause(cnf->clauses[i]);
        printf("\n");
    }
    if(cnf->clause_count>5) printf("...(剩余%d条子句未显示)\n",cnf->clause_count-5);
}

// 打印子句
void printClause(Clause* clause)
{
    ClauseNode* node=clause->head;
    while(node)
	{
        printf("%d ",node->literal);
        node=node->next;
    }
}

#endif //CNF_PARSER_H
