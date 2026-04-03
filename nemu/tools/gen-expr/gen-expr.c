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

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include <string.h>

// this should be enough
#define MAX_DEPTH 20
static char buf[65536] = {};
static uint32_t nbuf = 0;
static char code_buf[65536 + 128] = {}; // a little larger than `buf`
static char *code_format =
"#include <stdio.h>\n"
"int main() { "
"  unsigned result = %s; "
"  printf(\"%%u\", result); "
"  return 0; "
"}";
static void gen_num(int depth);
static void gen(char kuohao,int depth);
static void gen_rand_op(int depth);
	//左括号后不能有运算符
	//运算符后不能有右括号
	//右括号后不能有左括号
static void gen_rand_op(int depth){
	if(depth>=MAX_DEPTH){
		return;
	}
//	printf("gen_rand_op()");
	char option[] = {'+','-','*','/'};
	buf[nbuf++]=option[rand()%4];
	gen_num(++depth);
}
static void gen(char kuohao,int depth){
//	printf("kuohao -1 \n");
	if(depth>=MAX_DEPTH)return;
//	printf("kuohao -2 \n");
	if(kuohao == '(' && nbuf>0 && buf[nbuf-1]>='0' && buf[nbuf-1]<='9'){
		buf[nbuf++]='+';
	}
//		printf("kuohao1\n");
	buf[nbuf++]=kuohao;

//		printf("kuohao2\n");
	if(kuohao == ')')gen_rand_op(++depth);
}
static void gen_num(int depth){

	if(depth>=MAX_DEPTH){
		buf[nbuf++]=(rand()%9)+'1';
		return;
	}
//	printf("gen_num() \n");
	 int num = (rand()%9)+1;
	// while(num == 0 && buf[nbuf-1]=='/')num = rand()%9;
	 buf[nbuf++]=num+'0';
	 switch(rand()%3){
	 	case 0:
			gen_rand_op(++depth);
			break;
		case 1:
			gen_num(++depth);
		default:
			break;
	 }
}
static void gen_rand_expr(int depth) {
	//控制递归深度
	if(depth>= MAX_DEPTH){
		buf[nbuf++] = (rand()%9)+'1';
		return;
	}
	switch(rand()%3){
	case 0:
//		printf("expr case0\n");
		gen_num(depth+1);
		break;
	case 1:

//		printf("expr case1\n");
		gen('(',depth+1);
		gen_rand_expr(depth+1);
		gen(')',depth+1);
		break;
	default:

//		printf("expr default\n");
		gen_rand_expr(depth+1);
		gen_rand_op(depth+1);
		gen_rand_expr(depth+1);
		break;
	}
}
void init_buf(){
	while(nbuf-->0)buf[nbuf]='\0';
	nbuf=0;
}
int main(int argc, char *argv[]) {
  int seed = time(0);
  srand(seed);
  int loop = 1;
  if (argc > 1) {
    sscanf(argv[1], "%d", &loop);
  }
  int i;
  for (i = 0; i < loop; i++) {
	  init_buf();
    gen_rand_expr(0);
    sprintf(code_buf, code_format, buf);

    FILE *fp = fopen("/tmp/.code.c", "w");
    assert(fp != NULL);
    fputs(code_buf, fp);
    fclose(fp);

    int ret = system("gcc /tmp/.code.c -o /tmp/.expr");
    if (ret != 0) continue;

    fp = popen("/tmp/.expr", "r");
    assert(fp != NULL);

    int result;
    ret = fscanf(fp, "%d", &result);
    pclose(fp);

    printf("%u %s\n", result, buf);
  }
  return 0;
}
