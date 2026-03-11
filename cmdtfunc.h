

#include <stdint.h>
#include <inttypes.h>
#include <string.h>
#include <alloca.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/time.h>
#include <math.h>
#include <time.h>
#include <stack>
#include <deque>
#include <algorithm>
#include <cstring>
#include <iostream>
#include <omp.h>


#define INDEX uint64_t

#define T 4

typedef struct{
    INDEX left;
    INDEX right;
} de;

typedef struct {
    char col1[11];
    char* col2;
    char* col3;
} DataRow;


struct timeval startwtime, endwtime;
double seq_time;

INDEX thread;

INDEX BLOCK_SIZE;
INDEX CUTOFFBLOCK;
INDEX CACHETOTALSIZE;
INDEX lthread;
INDEX globalthread;

#define SORT_SWAP(x,y) {DataRow __SORT_SWAP_t = (x); (x) = (y); (y) = __SORT_SWAP_t;}

bool compareByKey(const DataRow& a, const DataRow& b) {
    return strcmp(a.col1, b.col1) <= 0;
}

static __inline INDEX SeqLomutoPartition(DataRow *arr,const INDEX left,const INDEX right,INDEX pivot){
    DataRow value = arr[pivot];
    INDEX index = left;
    INDEX i;
    for (i = left; i < right; i++) {
        if (compareByKey(arr[i],value)) {
            SORT_SWAP(arr[i], arr[index]);
            index++;
        }
    }
    return index;
}

static __inline INDEX Par(DataRow *arr,INDEX left,INDEX right,INDEX pivot){
	DataRow p = arr[pivot];
	
	INDEX i,j;
	INDEX size = right-left+1-1;
	INDEX Blocksize = BLOCK_SIZE/sizeof(DataRow);
	INDEX Blocks = size/Blocksize;
	INDEX BlockRemain = size%Blocksize;
	
	if(Blocks<=0){
		return SeqLomutoPartition(arr,left,right,pivot);
	}
	
	SORT_SWAP(arr[pivot], arr[left]);
	
	de temp;
	de ltemp;
	de ltemp2;
	INDEX k,t;
	std::deque <de> *deq = new std::deque <de>[thread];
	std::deque <de> dl;
	std::deque <de> dg;
	k=left+1;
	for(i=0;i<Blocks;i++){
		temp.left = k;
		temp.right = k+Blocksize-1;
		deq[i%thread].push_back(temp);
		k+=Blocksize;
	}
	
	if(BlockRemain>0){
		temp.left = k;
		temp.right = right;
		deq[i%thread].push_back(temp);
		Blocks++;
	}
#pragma omp parallel for private(i,j,ltemp,ltemp2) shared(arr,p,deq,dl,dg) num_threads(thread)
	for(t=0;t<thread;t++){
		while(deq[t].size()>0){

			#pragma omp critical
			{
				
			ltemp = deq[t].front();
			deq[t].pop_front();

			}

			ltemp2.right = ltemp.right;			
			
			INDEX index = ltemp.left;
			for(i=ltemp.left;i<=ltemp.right;i++){
				if(compareByKey(arr[i],p)){			
					SORT_SWAP(arr[i], arr[index]); 
					index++;
				}
			}
			
			ltemp.right = index-1;
			ltemp2.left = index;

			#pragma omp critical
			{
			dl.push_back(ltemp);
			dg.push_back(ltemp2);

			}	
		}
	}
	struct {
    	bool operator()(de a, de b)
    	{   
        	return a.left < b.left;
    	}   
	} cmpdeq;
	std::sort(dl.begin(), dl.end(), cmpdeq);
	std::sort(dg.begin(), dg.end(), cmpdeq);
	
	de dltemp;
	de dgtemp;
	INDEX aa;
	INDEX bb;
	
	do{
		dltemp = dl.back();
		j = dltemp.right;
		dl.pop_back();
		
		dgtemp = dg.front();
		i = dgtemp.left;
		dg.pop_front();
		
		while(j>=dltemp.left && i<=dgtemp.right && i<j){
			SORT_SWAP(arr[i], arr[j]);
			i++;
			j--;
		}
		
		if(j<dltemp.left && i>dgtemp.right&& i<j){
			//do nothing
		}
		else if(j<dltemp.left && i<j){
			dgtemp.left = i;
			dg.push_front(dgtemp);
		}
		else if(i>dgtemp.right && i<j){
			dltemp.right = j;
			dl.push_back(dltemp);
		}
		
	}while(i<j);
	j = SeqLomutoPartition(arr,dltemp.left,dgtemp.right,left);

	SORT_SWAP(arr[j-1], arr[left]);
	
	delete [] deq;
	
	return j-1;
}

static __inline void Sort(DataRow *arr, INDEX left, INDEX right){
	INDEX mid;
	INDEX new_pivot;
	thread = T;
	if(right<=left){
		return;
	}
	if( (right - left+1) < CUTOFFBLOCK/sizeof(DataRow) ){
		std::sort(&arr[left],&arr[right+1],compareByKey);
		return ;
	}
	
	mid = left + ((right - left)/2);

	if (compareByKey(arr[mid],arr[left])){
		SORT_SWAP(arr[mid], arr[left]);
	}
	if (compareByKey(arr[right],arr[mid])){
    	SORT_SWAP(arr[right], arr[mid]);
    }
    else{
    	goto jump_over3;
	}
	if (compareByKey(arr[mid],arr[left]))
		SORT_SWAP(arr[mid], arr[left]);
                
	jump_over3:;

	
	new_pivot = Par(arr,left,right,mid);
	
#pragma omp task 
	Sort(arr, left, new_pivot - 1);
#pragma omp task 
	Sort(arr, new_pivot + 1, right);

}


void ParSort(DataRow *arr, const size_t size) {
    if (size == 0) {
        return;
    }
    omp_set_nested(1);
	#pragma omp parallel 
    #pragma omp single
    {
	Sort(arr,0,size-1);

    }
}
