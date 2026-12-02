#include <stdio.h>
#include "global.h"
#include "parser.h"
#include "translation.h"

void Parser::Init()
{
	FillProductionTable();
	FillDriveTable();
}

void Parser::FillProductionTable ()
{
	FILE* fp = fopen("res/grammer_number_transed.txt", "r");
	if (fp == NULL)
	{
		fprintf(stderr, "Error opening grammer file.\n");
		exit(-1);
	}
	int num;
	int row_index = -1, col_index = -1;
	memset(production_table_, 0, sizeof(production_table_));
	while (fscanf(fp, "%d", &num)== 1)
	{
		col_index = -1;
		production_table_[++row_index][++col_index] = num;
		while (fscanf(fp, "%d", &num) == 1)
			production_table_[row_index][++col_index] = num;
		production_length_[row_index] = col_index;
		fgetc(fp);
	}
	fclose(fp);
}

void Parser::FillDriveTable()
{
	// shift -> positive numbers, reduce -> negative numbers
	FILE* fp = fopen("res/drive_table.txt", "r");
	if (fp == NULL)
	{
		fprintf(stderr, "Error opening action file.\n");
		exit(-1);
	}
	int i, j, val;
	for (int i = 0; i < kMaxStateNum; i++){
		for (int j = 0; j < kMaxVarNum; j++)
			drive_table_[i][j] = Fail;
	}

	while (fscanf(fp, "%d,%d,%d", &i, &j, &val) == 3)
		drive_table_[i][j] = val;
	fclose(fp);
}

/*
grammer production # encodes form 0,
shift -> 
reduce -> negative
state from 0
*/


bool Parser::Startup()
{
	FILE* outfp = fopen("output/reduction.txt", "w");

	size_t token_vec_index = 0;
	TokenType crt_token = token_vec.empty() ? T_FINAL : token_vec[0].type;
	bool accepted = false;

	int action, state_goto;

	Item *it = new Item();
	it->state = 0;
	it->attr.token_type = T_FINAL;
	st.Push(it);

	while (true)
	{
		action = drive_table_[st.Top()->state][crt_token];
		if (action == Acc)
		{
			accepted = error_vec.empty();
			if (accepted)
			{
				printf("Acc!\n");
				PrintIntercode();
				PrintSymTable();
			}
			break;
		}
		if (action == Fail)
		{
			int error_line = crt_token == T_FINAL ? line_number : token_vec[token_vec_index].line;
			error_vec.push_back(ErrorItem(error_line, "Unexpected token: " + string(GetLiteral(crt_token))));
			break;
		}
		if (action > 0)
		{
			TokenItem& token = token_vec[token_vec_index];
			Item* it = new Item();
			it->state = action;
			it->attr.token_type = crt_token;
			it->attr.line = token.line;
			if (crt_token == T_ID)
				it->attr.name_addr = token.val.name_addr;
			else if (crt_token == T_INT)
				it->attr.int_val = token.val.int_val;
			else if (crt_token == T_REAL)
				it->attr.real_val = token.val.real_val;
			st.Push(it);
			++token_vec_index;
			crt_token = token_vec_index < token_vec.size() ? token_vec[token_vec_index].type : T_FINAL;
		}
		else if (action < 0 )
		{			
			action *= -1;
			Item* it = new Item();
			(*production[action].f)(it);

			for (int i = 0; i < production_length_[action]; ++i)
			{
				delete st.Top();
				st.Pop();
			}	

			fprintf(outfp, "No. %d\t %s \n", action, production[action].description);
			printf("No. %d\t %s\n", action, production[action].description);
			
			it->attr.token_type = (TokenType)production_table_[action][0];
			state_goto = drive_table_[st.Top()->state][it->attr.token_type];
			it->state = state_goto;
			if (state_goto == Fail)
			{
				delete it;
				ErrorHandle("Trapped in error state \n");
				break;
			}			
			st.Push(it);
			//printf("Shift in state %d and var %d \n", it->state, it->attr.token_type);
		}
		else
		{
			ErrorHandle("Unknown error");
			break;
		}
	}
	fclose(outfp);

	while (!st.Empty())
	{
		delete st.Top();
		st.Pop();
	}
	return accepted;
}
