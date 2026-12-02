#ifndef __GLOBAL_H__
#define __GLOBAL_H__

#include <stdlib.h>
#include <cstring>
#include <vector>
#include <map>
#include <string>

using namespace std;

#include "general_stack.h"

const int kReadBufferSize = 4096;
const int kTokenMaxLen = 128;
const int kStringMaxLen = 12;
const int kCommentMaxLen = 12;
const int kTokenNameArrLen = 1024 * 8;
const int kErrorMaxNum = 1024;

const int kMaxProductionRightLen = 20;
const int kMaxProductionNum = 100;

const int kStateTypeNum = 200;

const int kOutOfRangeException = 1;

const int kMaxStateNum = 256;
const int kMaxVarNum = 300;

const int MAX_INTERCODE_LINE = 1024;
const int INTER_CODE_OP_LEN = 12;

typedef enum TokenType
{
	T_AND, T_ARRAY, T_BEGIN, T_CASE, T_CONST, T_DIV, T_DO, T_DOWNTO, T_ELSE, T_END,
	T_FILE, T_FOR, T_FUNCTION, T_GOTO, T_IF, T_IN, T_LABEL, T_MOD, T_NIL, T_NOT, 
	T_OF, T_OR, T_PACKED, T_PROCEDURE, T_PROGRAM, T_RECORD, T_REPEAT, T_SET, T_THEN, T_TO,
	T_TYPE, T_UNTIL, T_VAR, T_WHILE, T_WITH,
	T_INT_TYPE, T_REAL_TYPE, 
	T_TRUE, T_FLASE,

	T_ADD, T_SUB, T_MUL, T_ADDE, T_SUBE, T_MULE, T_DIVE, T_POW,
	T_EQL, T_NEQ, T_GT, T_GTE, T_LT, T_LTE,
	T_COMMA, T_COLON, T_SEMICL, T_SLASH, T_EXC, T_QUESTION,
	T_SHARP, T_DOT, T_CONT, T_LPAR, T_RPAR, T_LBRKPAR, T_RBRKPAR, T_ASS, T_DOUBLE_DOT,
	T_INT, T_REAL, 

	T_ID, T_STR, 
	T_FINAL,			//Do not add this to compiler_bench

	V_program,
	V_subprogram_declarations, V_identifier_list, V_declarations, V_declaration, V_type,
	V_standard_type, V_subprogram_declaration, V_subprogram_head, V_arguments, V_parameter_list,
	V_optional_statements, V_statement_list, V_statement, V_procedure_statement, V_compound_statement,
	V_return_statement, V_variable, V_exp_item, V_bool_exp_item, V_bool_exp,
	V_expression_list, V_term, V_factor, V_sign, V_relop,
	V_addop, V_mulop, V_num, V_M_FOR, V_M_quad,
	V_N_IF, V_M_function, V_M_procedure, V_N_repeat, V_M_program,
	V_start,
}TokenType;

static const char* word_list[] = {
	"and", "array", "begin", "case", "const", "div", "do", "downto", "else",
	"end", "file", "for", "function", "goto", "if", "in", "label",
	"mod", "nil", "not", "of", "or", "packed", "procedure", "program",
	"record", "repeat", "set", "then", "to", "type", "until", "var",
	"while", "with",
	"integer", "real",
	"true", "false",

	"+", "-", "*", "+=", "-=", "*=", "/=", "**",		//8, 0
	//T_EQL, T_NEQ, T_GT, T_GTE, T_LT, T_LTE,
	"=", "<>", ">", ">=", "<", "<=",					//6, 8
	//T_COMMA, T_COLON, T_SEMICL, T_SLASH, T_EXC, T_QUESTION,
	",", ":", ";", "/", "!", "?",						//6, 14
	//T_SHARP, T_DOT, T_CONT, T_LPAR, T_RPAR, T_LBRKPAR, T_RBRKPAR, T_ASS, T_DOUBLE_DOT,
	"#", ".", "&", "(", ")", "[", "]", ":=", "..",		//9, 20
	//T_INT, T_REAL, T_ID, T_STR, T_FINAL
	"int_num", "real_num", 
	
	"id", "string", 	
	"$",			//5, 29

	"program",
	"subprogram_declarations", "identifier_list", "declarations", "declaration", "type",
	"standard_type", "subprogram_declaration", "subprogram_head", "arguments", "parameter_list",
	"optional_statements", "statement_list", "statement", "procedure_statement", "compound_statement",
	"return_statement", "variable", "exp_item", "bool_exp_item", "bool_exp",
	"expression_list", "term", "factor", "sign", "relop",
	"addop", "mulop", "num", "M_FOR", "M_quad",
	"N_IF", "M_function", "M_procedure", "N_repeat", "M_program",
	"start",
};

typedef enum ParserStateType
{
	Acc = 1023, Fail = 254,
}ParserStateType;

typedef struct _ErrorItem
{
	int line;
	string description;
	_ErrorItem(int _line, const string& _description)
	{
		line = _line;
		description = _description;
	}
} ErrorItem;

typedef struct _TokenItem
{
	int line;
	TokenType type;
	typedef union _TokenValue
	{
		char* name_addr;
		int int_val;
		double real_val;
	}TokenVlaue;

	TokenVlaue val;

	_TokenItem(){ line = 0; }
	_TokenItem(TokenType _type, int _line)
	{
		type = _type;
		line = _line;
		val.name_addr = NULL;
	}
	_TokenItem(TokenType _type, char* _name_addr, int _line)
	{
		type = _type;
		line = _line;
		val.name_addr = _name_addr;
	}
	_TokenItem(TokenType _type, int _int_val, int _line)
	{
		type = _type;
		line = _line;
		val.int_val = _int_val;
	}
	_TokenItem(TokenType _type, double _real_val, int _line)
	{
		type = _type;
		line = _line;
		val.real_val = _real_val;
	}
}TokenItem;

typedef struct _BackpatchListItem
{
	int quad;
	struct _BackpatchListItem* next;
}BackpatchListItem;

typedef enum _SymType
{
	Int, Real, String, Char, Array, Func, SymTableType
}SymType;

typedef struct _ItemAttribute
{
	int line;

	TokenType token_type;
	SymType type;
	string  name_addr;
	int int_val;
	double real_val;
	
	int quad;
	int again;
	
	vector<string> idn_vec;

	BackpatchListItem* truelist;
	BackpatchListItem* falselist;
	BackpatchListItem* nextlist;
	BackpatchListItem* title;
	_ItemAttribute()
	{
		line = 0;
		name_addr = string("**");
		truelist = falselist = nextlist = NULL;
		idn_vec.clear();
		int_val = 0;
		real_val = 0;

	}
}ItemAttribute;

typedef struct _Item
{
	int state;
	ItemAttribute attr;
	_Item()
	{
		attr.name_addr = "**";
		attr.truelist = attr.falselist = attr.nextlist = NULL;
		attr.idn_vec.clear();
		attr.int_val = 0;
		attr.real_val = 0;
	}
}Item;

typedef enum _Format
{
	F_Z_ASS_X_OP_Y, F_Z_ASS_OP_Y, F_Z_ASS_X,
	F_IF_E1_RELOP_E2_GOTO, F_GOTO, F_IF_E_GOTO,
	F_PARAM, F_CALL_PARAM_N, F_RET, F_TITLE_FUNC, F_TITLE_PROCEDURE
}Format;

typedef struct _CodeLine
{
	Format fmt;
	string arg1 ;
	string arg2 ;
	string op;
	string result;

	_CodeLine(Format _fmt, string _op, string _arg1, string _arg2, string _result)
	{
		fmt = _fmt;
		op = _op;
		arg1 = _arg1;
		arg2 = _arg2;
		result = _result;
	}
}CodeLine;

typedef struct _Code
{
	int label[MAX_INTERCODE_LINE];
	vector<CodeLine> code;

	int crt_quad;		//the last valid quad index 
	_Code()
	{
		code.clear();
		crt_quad = -1;
	}
}Code;

typedef struct _Production
{
	int left;
	char description[200];
	void(*f)(Item *);
}Production;

extern Production production[];


bool static IsHex(char ch)
{
	if ((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F'))
		return true;
	return false;
}

bool static IsOct(char ch)
{
	if (ch >= '0' && ch <= '7')
		return true;
	return false;
}

bool static IsBin(char ch)
{
	if (ch == '0' || ch == '1')
		return true;
	return false;
}

template<typename T>
int GetArrayLen(T& arr)
{
	return sizeof(arr) / sizeof(arr[0]);
}

void ErrorHandle(const char* _msg);

void ErrorPrint();

const char* GetLiteral(int index);

char* IntToStr(int i);
char* RealToStr(double i);

void PrintIntercode();
void PrintSymTable();

extern int line_number;
extern int tmp_count;

extern map<std::string, int> keyword_table;

extern char token_name_arr[kTokenNameArrLen];
extern int token_name_arr_tail;

extern vector<TokenItem> token_vec;
extern vector<ErrorItem> error_vec;
extern GeneralStack<Item*> st;

extern Code intercode;

#endif