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
  }

  head = NULL;
  free_ = wp_pool;
}

/* TODO: Implement the functionality of watchpoint */
WP* new_wp(uint32_t addr){
	/*
	if(free_ == NULL){
		printf("wp_pool is empty\n");
		assert(0);
	}
	if(head == NULL){
		head = free_;
		head->addr = addr;
		head->data = (uint32_t)paddr_read(addr,4);
		head->isHead = true;
		free_ = free_->next;
		head->next = NULL;
		return head;
	}
	int i;
	for(i = 0;i<NR_WP;i++){
	    if(!free_->isHead){
		WP* temp = head;
		while(temp->isHead){temp = temp->next;}
		temp->next = free_;
	        temp->next->addr = addr;
		temp->next->data = (uint32_t)paddr_read(addr,4);
		temp->next->isHead = true;

		if(i != NR_WP-1)free_ = free_->next;
		temp->next->next = NULL;
		return temp->next;	
	    }
	}*/
	int i;
	WP* temp = free_;
	for(i = 0;i<NR_WP;i++){
		if(!temp->isHead){
               		temp->addr = addr;
               		temp->data = (uint32_t)paddr_read(addr,4);
                	temp->isHead = true;
			return temp;
		}else 
			temp = temp->next;
	
	}
	printf("wp_pool is empty\n");
	return NULL;
}
void free_wp(int NO){
	int i;
	WP* temp = free_;
	for(i = 0;i<NR_WP;++i){
		if(temp->NO == NO){
			temp->isHead = false;
			return;
		}
		temp=temp->next;
	}
	printf("not NO please check again\n");
	return;
}
