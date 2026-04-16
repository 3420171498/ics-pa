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

#include "sdb.h"

#define NR_WP 32
/*
typedef struct watchpoint {
  int NO;
  struct watchpoint *next;
  uint32_t addr;
  uint32_t data;
  bool isHead;
  */ /* TODO: Add more members if necessary 
} WP;*/

static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
    wp_pool[i].isHead = false;
    wp_pool[i].data = 0;
  }

  head = NULL;
  free_ = wp_pool;
}
void isa_watchpoint_display(){
	if(head == NULL)return;
	printf("Num     Type           Address    What\n");
	WP* temp = head;
	while(temp!=NULL){
		printf("%d     %d           %x    %s\n",temp->NO,temp->type,temp->addr,temp->expr);
		temp=temp->next;
	}
}
/* TODO: Implement the functionality of watchpoint */
WP* new_wp(char* expr_){
	if(head == NULL){
		bool success = true;
		wp_pool[0].data = expr(expr_,&success);
		if(!success)return NULL;
		head = &wp_pool[0];
		head->next = NULL;
		head->isHead = true;
		strcpy(head->expr,expr_);
		return head;
	}
	WP* temp = head;
	while(temp->next!=NULL)temp=temp->next;
	int i;
	for(i = 1;i<NR_WP;i++){
		if(!(wp_pool[i].isHead)){	
			bool success = true;
			wp_pool[i].data=expr(expr_,&success);
			if(success == false)return NULL;
			strcpy(wp_pool[i].expr,expr_);
			wp_pool[i].isHead=true;
			wp_pool[i].next=NULL;
			wp_pool[i].type = strchr(temp->expr, '$')==NULL?WATCHPOINT:HW_WATCHPOINT;
			temp->next = &wp_pool[i];
			return temp->next;			
		}
	}
	return NULL;
}
void free_wp(int NO){
	if(head->NO == NO){
		head->isHead = false;
		wp_pool[head->NO] = *head;
		head = head->next;
		printf("delete %d\n",NO);
		return;
	}
	WP* temp = head;
	WP* prev = temp;
	while(temp!=NULL){
		if(temp->NO == NO){
			temp->isHead = false;
			wp_pool[NO] = *temp;
			prev->next = temp->next;
			printf("delete %d\n",temp->NO);	
			return;	
		}
		prev = temp;
		temp=temp->next;
	}
	printf("not NO please check again\n");
	return;
}
void wp_expr(){
	WP* temp = head;
	bool success = true;
	uint32_t newData = 0;
	while(temp!=NULL){
		newData = expr(temp->expr,&success);
		assert(success);
		if(newData != temp->data){
			printf("watchpoint:%d :%s\n",temp->NO,temp->expr);
			printf("old data = %x\n new data = %x\n",temp->data,newData);
			temp->data=newData;
			nemu_state.state = NEMU_STOP;
		}
		temp=temp->next;
	}

}
