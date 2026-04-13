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
WP* new_wp(char* expr){
	if(head == NULL){
		head = &wp_pool[0];
		head->next = NULL;
		head->isHead = true;
		head->expr=expr;
		return head;
	}
	WP* temp = head;
	while(temp->next!=NULL)temp=temp->next;
	int i;
	for(i = 1;i<NR_WP;i++){
		if(!(wp_pool[i].isHead)){	
			wp_pool[i].expr=expr;
			wp_pool[i].isHead=true;
			wp_pool[i].next=NULL;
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
		printf("123123123123\n");
		if(temp->NO == NO){
			temp->isHead = false;
			wp_pool[NO] = *temp;
			prev->next = temp->next;
			printf("delete %d\n",temp->NO);		
		}
		prev = temp;
		temp=temp->next;
		return;
	}
	temp=temp->next;
	printf("not NO please check again\n");
	return;
}
