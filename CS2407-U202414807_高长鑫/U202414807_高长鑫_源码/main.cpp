#include "def.h"
#include "cnf_parser.h"
#include "dpll.h"
#include "utils.h"
#include "sudoku.h"

int main()
{
	int choice=1;
	while(choice)
	{
		system("cls");
		printf("\n======= 菜单 =======\n");
		printf("1.SAT求解\n");
		printf("2.数独游戏\n");
		printf("0.退出\n");
		printf("请选择功能(0-2):");
		scanf("%d",&choice);
		switch(choice)
		{
			case 1:
			{
				SovleSAT();
				break;
			}
			case 2:
			{
				PlaySudoku();
				break;
			}
			case 0:
				break;
			default:
			{
				printf("无效的操作编号！\n");
				getchar();getchar();
			}
		}
	}
	printf("欢迎下次使用该程序！\n");
	return 0;
}
