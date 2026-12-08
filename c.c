#include <pthread.h>
#include <bits/pthreadtypes.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <assert.h>

typedef int litem;

typedef struct t_list {
	pthread_rwlock_t rwlock;
	litem *arr;
	uint used; // arr[2] will mean used is 3, used is last free pos
	uint size; // max size, initial val of 100. comp will be
} list;

typedef struct t_threadinfo {
	list* l;
	pthread_t threadid;
	int max;
} threadinfo;


list * init();

int append(list* l, litem nval);

int get(list * l, int idx, litem *dst);

litem put(list * l, int idx, litem src);

int len(list *l);

void free_list(list *l);

void * thread_main(void* targ){
	threadinfo *tinf = (threadinfo*)targ;

	for (int i = 1; i <= tinf->max; i++){
		append(tinf->l, (litem)i);
	}
	pthread_exit(NULL);
}

int main(int argc, char *argv[]){
	if(argc < 3) {
		printf("Usage: %s nthreads max\n", argv[0]);
		return -1;
	}
	int nthreads = atoi(argv[1]);
	assert(nthreads > 0);
	int max = atoi(argv[2]);
	assert(max > 0);

	threadinfo *tinfo = malloc(nthreads*sizeof(threadinfo));
	assert(tinfo != NULL);

	list * L = init();

	for (int m = 0; m < nthreads;m++){
		tinfo[m].l = L;
		tinfo[m].max = max;
		if (pthread_create(
					&tinfo[m].threadid,
					NULL,
					thread_main,
					&tinfo[m]) != 0)
		{assert(0);}
	}

	for (int m = 0; m < nthreads;m++){
		pthread_join(tinfo[m].threadid, NULL);
	}

	long sum = 0;
	for (int i = 0; i < L->used; i++){
		sum += L->arr[i];
	}
	free_list(L);
	printf("sum=%ld\n", sum);
}

list * init(){
	list * l = malloc(sizeof(list));
	if (l == NULL){
		return NULL;
	}

	l->used = 0;
	l->size = 100;
	l->arr = malloc(sizeof(litem)*l->size);
	if (l->arr == NULL){
		free(l);
		return NULL;
	}
	pthread_rwlock_init(
			&l->rwlock,
			NULL);
	return l;
}

int double_capacity(list* l){// only called from append which is writer locked, should be safe
	l->size = l->size*2;

	litem* narr = malloc(sizeof(litem)*l->size);
	if (narr == NULL) {return -1;}

	memcpy(narr, l->arr, sizeof(litem)*(l->size/2));
	free(l->arr);
	l->arr = narr;
	return 0;
}

int append(list* l, litem nval){
	pthread_rwlock_wrlock(&l->rwlock);
	if (l->used >= l->size-1) {
		if (double_capacity(l) == -1) {return -1;}
	}

	//l->arr[l->used++] = nval; idr if this works that way :P
	l->arr[l->used] = nval;
	l->used++;

	pthread_rwlock_unlock(&l->rwlock);
	return 0;
}

int get(list * l, int idx, litem *dst){
//	if (l->used == 0){
	pthread_rwlock_rdlock(&l->rwlock);

	if (idx >= 0) {
		if (idx >= l->used) {
			idx = l->used;
		}
		*dst = l->arr[idx-1];
		pthread_rwlock_unlock(&l->rwlock);
		return 0;
	} else { //idx < 0
		if (idx*-1 >= l->used){
			idx = -1*(l->used);
		}
		*dst = l->arr[l->used+idx];
		pthread_rwlock_unlock(&l->rwlock);
		return 0;
	}
}


litem put(list * l, int idx, litem src){
	pthread_rwlock_wrlock(&l->rwlock);
	if (idx >= 0) {
		if (idx >= l->used) {
			idx = l->used;
		}
		idx--;
	} else { //idx < 0
		if (idx*-1 >= l->used){
			idx = -1*(l->used);
		}
		idx = l->used+idx;
	}
	l->used++;
	litem temp = l->arr[idx];
	litem temp2;
	l->arr[idx] = src;
	for(int i = idx+1; i < l->used; i++){
		l->arr[i]=temp2;
		l->arr[i] = temp;
		temp = temp2;
	}
	pthread_rwlock_unlock(&l->rwlock);
	return src;
}

int len(list *l){
	pthread_rwlock_rdlock(&l->rwlock);
	int _ = l->size;
	pthread_rwlock_unlock(&l->rwlock);
	return _;
}

void free_list(list *l){
	if (l == NULL) {return;}
	else if (l->arr == NULL) {pthread_rwlock_destroy(&l->rwlock);free(l); return;}
	else {pthread_rwlock_destroy(&l->rwlock);free(l->arr); free(l); return;}
}
