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
#include <cpu/cpu.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "sdb.h"
//#include "reg.h"
#include <regex.h>
static int is_batch_mode = false;
void init_regex();
void init_wp_pool();
/* We use the `readline' library to provide more flexibility to read from stdin. */
static char* rl_gets() {
  static char *line_read = NULL;

  if (line_read) {
    free(line_read);
    line_read = NULL;
  }

  line_read = readline("(nemu) ");

  if (line_read && *line_read) {
    add_history(line_read);
  }

  return line_read;
}

static int cmd_c(char *args) {
  cpu_exec(-1);
  return 0;
}


static int cmd_q(char *args) {
  return -1;
}

static int cmd_help(char *args);

static int cmd_si(char *args){
	if(args == NULL)
	cpu_exec(1);
	else 
	cpu_exec((uint64_t)((*args)-'0'));
	return 0;	

}
static int cmd_info(char *args)
{
	assert(args);
	if(*args == 'w'){
		isa_watchpoint_display();
		return 0;
	}
	isa_reg_display(args);
	return 0;
}
static int cmd_x(char* args){
	if(args==NULL){
		printf("write n and expr\n");
		return 0;
	}
	 char* arg1 =strtok(args," ");
	 char* arg2 =strtok(NULL," ");

	if(arg1==NULL||arg2==NULL){
		printf("wirte n and expr\n");
		return 0;
	}
	int n =atoi(arg1);
	paddr_t addr = (paddr_t)strtol(arg2,NULL,16);
	for(int i =0;i<n;i++){
		printf(ANSI_FMT("%#08x:",ANSI_FG_CYAN),addr);
		for(int j =0;j<4 && i<n;j++,i++){
			uint32_t val = paddr_read(addr,4);
			printf("%08x",val);
			addr+=4;
		}
		printf("\n");
	}
	return 0;
}
static int cmd_p(char* args){
	assert(args);
	bool success = true;
       uint32_t ret =  expr(args,&success);
       if(!success)
	       return -1;
       else
	       printf("%x\n",ret);
       return 0;

}
static int cmd_w(char* args){
	assert(args);
	WP* newWp = new_wp(args);
	if(newWp == NULL){
		printf("no free WP, please free later again\n");
		return 0;	
	}
	if(newWp->type == HW_WATCHPOINT)
	printf("HW_WATCHPOINT: %d: %s\n",newWp->NO,newWp->expr);
	else
	printf("WATCHPOINT: %d: %s\n",newWp->NO,newWp->expr);
	return 0;
}
static int cmd_d(char* args){
	assert(args);
	int NO = (int)strtol(args,NULL,0);
	free_wp(NO);
	return 0;
}
static struct {
  const char *name;
  const char *description;
  int (*handler) (char *);
} cmd_table [] = {
  { "help", "Display information about all supported commands", cmd_help },
  { "c", "Continue the execution of the program", cmd_c },
  { "q", "Exit NEMU", cmd_q },
  {"si","step n, n default 1",cmd_si},
  {"info","info r OR info w",cmd_info},
  {"x","x N expr",cmd_x},
  {"p","compute expr value",cmd_p},
  {"w","set a watchpoint",cmd_w},
  {"d","delete a watchpoint",cmd_d},
  /* TODO: Add more commands */

};

#define NR_CMD ARRLEN(cmd_table)

static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i ++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  }
  else {
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}

void sdb_set_batch_mode() {
  is_batch_mode = true;
}

void sdb_mainloop() {
  if (is_batch_mode) {
    cmd_c(NULL);
    return;
  }

  for (char *str; (str = rl_gets()) != NULL; ) {
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) { continue; }

    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef CONFIG_DEVICE
    extern void sdl_clear_event_queue();
    sdl_clear_event_queue();
#endif

    int i;
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
        if (cmd_table[i].handler(args) < 0) { return; }
        break;
      }
    }

    if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
  }
}

void init_sdb() {
  /* Compile the regular expressions. */
  init_regex();

  /* Initialize the watchpoint pool. */
  init_wp_pool();
}
