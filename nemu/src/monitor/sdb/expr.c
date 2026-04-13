/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <isa.h>

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>
#include "../../../../include/memory/paddr.h"
enum {
  TK_NOTYPE = 256, TK_EQ,TK_NEQ,TK_AND,
  TK_NUMBER,
  TK_HEX,
  TK_LETTER,
  TK_REG,
  TK_DEREF,
  /* TODO: Add more token types */

};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {

  /* TODO: Add more rules.
   * Pay attention to the precedence level of different rules.
   */

  {" +", TK_NOTYPE},    // spaces
  {"\\+", '+'},  // plus
  {"\\-",'-'},
  {"\\*",'*'},
  {"\\/",'/'},
  {"\\(",'('},
  {"\\)",')'},
  {"==", TK_EQ},
  {"!=",TK_NEQ},  // equal
  {"&&",TK_AND},
  {"[0-9]",TK_NUMBER},	
  {"\\$",'$'},
  {"[a-zA-Z]",TK_REG},
};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[32];
} Token;
#define MAX_TOKEN 10240
static Token tokens[MAX_TOKEN] __attribute__((used)) = {};
static int nr_token __attribute__((used))  = 0;
static int add_symbol(char* substr){
	if(nr_token==MAX_TOKEN)
		return 0;
//	tokens[nr_token].type='+';
	int i;
        for(i = 0;i<32;++i){
		if(tokens[nr_token].str[i]=='\0'){
			tokens[nr_token].str[i]=*substr;
			nr_token++;
			return 0;
		}
	}
	return 0;
}
static int add_number(char* substr){
	if(nr_token==MAX_TOKEN)
                return 0;
  //      tokens[nr_token].type=TK_NUMBER;
        int i = 0;
/*
	while((*substr>='0' && *substr<='9')|| *substr=='x' || *substr=='X'){
		tokens[nr_token].str[i] = *substr;
		++i;
		++substr;
	}*/
	
        for(i = 0;i<32;++i){
                if(tokens[nr_token].str[i]=='\0'){
                        tokens[nr_token].str[i]=*substr;
                        break;
                }
        }
	if((*(substr+1)<'0'||*(substr+1)>'9')&&*(substr+1)!='x' && *(substr+1)!='X')
		nr_token++;
        return 0;

}
static void add_letter(char* substr){
	int i = 0;
	for(i = 0;i<32;++i){
                 if(tokens[nr_token].str[i]=='\0'){
                         tokens[nr_token].str[i]=*substr;
                         break;
                 }
        }
//	tokens[nr_token].str[i] = *substr;
	if((*(substr+1)<'a'||*(substr+1)>'z')&&(*(substr+1)<'A' || *(substr+1)>'Z'))
		nr_token++;
}
static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;
  for(int i =0;i<MAX_TOKEN;++i){
  	memset(tokens[i].str,0,sizeof(tokens[i].str));
  }
  while (e[position] != '\0') {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i ++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
            i, rules[i].regex, position, substr_len, substr_len, substr_start);

        position += substr_len;
//	printf("position=%d\n",position);
        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */

        switch (rules[i].token_type) {
		case TK_NOTYPE:
			break;
		case '+':
		case '-':
		case '*':
		case '/':
		case '(':
		case ')':
		        tokens[nr_token].type=rules[i].token_type;
		        add_symbol(substr_start);
			break;
		case '$':
			tokens[nr_token].type=TK_REG;
			break;
		case TK_NUMBER:
			tokens[nr_token].type=TK_NUMBER;
			add_number(substr_start);
			break;
		case TK_REG:
			if(tokens[nr_token].type==TK_NUMBER){
				tokens[nr_token].type=TK_HEX;
				add_number(substr_start);
				break;
			}
			//reg
		//	tokens[nr_token].type=TK_LETTER;
			add_letter(substr_start);
			break;
		case TK_EQ:
		case TK_NEQ:
		case TK_AND:
			tokens[nr_token].type=rules[i].token_type;
			tokens[nr_token].str[0]=*substr_start;
			tokens[nr_token++].str[1]=*substr_start;
			break;

          default: //添加到token数组
		   break;
        }

        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  return true;
}
static int check_parenthesis(int p,int q){
	/*"(2 - 1)"             // true
"(4 + 3 * (2 - 1))"   // true
"4 + 3 * (2 - 1)"     // false, the whole expression is not surrounded by a matched
                      // pair of parentheses
"(4 + 3)) * ((2 - 1)" // false, bad expression
"(4 + 3) * (2 - 1)"   // false, the leftmost '(' and the rightmost ')' are not matched
		      // */
	if((tokens[p].type!='(')||(tokens[q].type!=')')){
		return 0;
	}
	int balance = 0;
	int i;
	for(i = p+1;i<q;++i){
		 if(tokens[i].type==')')balance--;
		 if(balance<0)return 0;
		 if(tokens[i].type=='(')balance++;
	}
	if(!balance)return 1;
	return 0;
}
static int confirm_main_opreator(int p,int q){
	int option = -1;
	int balance = 0;
	
	for(int i = p;i<=q;++i){
		if(tokens[i].type=='('){
                                for(int j = i;j<=q;++j){
                                        if(tokens[j].type=='('){
                                                balance++;
                                        }
                                        else if(tokens[j].type==')'){
                                                balance--;
                                        }
                                        if(balance == 0){ 
                                                i = j;
                                                break;
                                        }
                                //      TODO();
                                //      (2)/1*7-8+(3-9-7-7)
                                }
                        }
                        else if(tokens[i].type==TK_EQ || tokens[i].type==TK_NEQ || tokens[i].type==TK_AND){
                                option=i;
                        }

	}
	if(option == -1){
	 for(int i = p;i<=q;++i){
                        if(tokens[i].type=='('){
				for(int j = i;j<=q;++j){
					if(tokens[j].type=='('){
						balance++;
					}
				        else if(tokens[j].type==')'){
						balance--;
					}
					if(balance == 0){
						i = j;
						break;
					}
				//	TODO();
				//	(2)/1*7-8+(3-9-7-7)
				}
                        }
			else if(tokens[i].type=='+' || tokens[i].type=='-'){
                                option=i;
                        }
		/*	else if(tokens[i].type=='*' || tokens[i].type=='/'){
				option=i;
			}*/
                }
	}
                if(option==-1){
                        for(int i = p;i<=q;++i){
				if(tokens[i].type=='('){
                                for(int j = i;j<=q;++j){
					if(tokens[j].type=='('){
						balance++;
					}
				        else if(tokens[j].type==')'){
						balance--;
					}
					if(balance == 0){
						i = j;
						break;
					}
                                      // else
                                        //       TODO();
                                	}
                        	}
				else if(tokens[i].type=='*' || tokens[i].type=='/'){
                                         option=i;
                                }
                        }
                }
		if(option == -1){
			for(int i = p;i<=q;++i){
                                if(tokens[i].type=='('){
                                for(int j = i;j<=q;++j){
                                        if(tokens[j].type=='('){
                                                balance++;
                                        }
                                        else if(tokens[j].type==')'){
                                                balance--;
                                        }
                                        if(balance == 0){
                                                i = j;
                                                break;
                                        }
                                      // else
                                        //       TODO();
                                        }
                                }
                                else if(tokens[i].type==TK_DEREF){
                                         option=i;
                                }
                        }

		}

		return option;
}
void getreg_value(int p){
	bool success = true;
        uint32_t ret = isa_reg_str2val(tokens[p].str,&success);
        char str[32];
        snprintf(str,sizeof(str),"%u",ret);
        int i = 0;
        while(str[i]!='\0'){
                tokens[p].str[i]=str[i];
                ++i;
        }
        tokens[p].str[i] = '\0';
}
word_t eval(int p,int q,bool* success){
	if(p>q){
		printf("bad expression please check again\n");
		*success = false;
		return -1;
	}
	else if(p == q){
		if(tokens[p].type==TK_REG){
			getreg_value(p);
		}
		return strtol(tokens[p].str,NULL,0);
	}
	else if(check_parenthesis(p,q)==true){
		return eval(p+1,q-1,success);
	}
	else{
		//确定主运算符
		int option= confirm_main_opreator(p,q);
		if(option == -1){
			//bad expression...
			printf("bad option please check again\n");
			*success = false;
			return -1;
		}
		int val1=0;
		if(tokens[option].type != TK_DEREF)val1=eval(p,option-1,success);
		int val2=eval(option+1,q,success);
		switch(tokens[option].type){
			case '+':
				return val1+val2;
			case '-':
				return val1-val2;
			case '*':
				return val1*val2;
			case '/':
				return val1/val2;
			case TK_EQ:
				return val1==val2;
			case TK_NEQ:
				return val1!=val2;
			case TK_AND:
				return val1&&val2;
			case TK_DEREF:
				return paddr_read(val2,4);
			default:
				assert(0);
		
	 	}

    	   }	 
}
word_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }
/*  for(int i = 0;i<32;++i){
		printf("tokens[%d].str=%s\n",i,tokens[i].str);
  }*/
  int i = 0;
  for (i = 0; i < nr_token; i ++) {
  if (tokens[i].type == '*' && (i == 0 || tokens[i - 1].type == '+' || tokens[i-1].type=='-'||
			  tokens[i-1].type=='*' || tokens[i-1].type=='/' || tokens[i-1].type=='(')) {
    tokens[i].type = TK_DEREF;
    
  }
}
  
  return eval(0,nr_token-1,success);
}

  /* TODO: Insert codes to evaluate the expression. */
//  TODO();

