#include <iostream>
#include <list>
#include <functional>
#include <stdlib.h>
#include <cstring>
#include<pthread.h>
#include<functional>
#include<vector>
#include<chrono>

using namespace std;

struct thread_args{
    int low1;
    int high1;
    function<void(int)> lambda;//stored to convert to function pointer from lambda exp for pthread_create
    int low2;
    int high2;
    function<void(int,int)> lambda2;//the lambda here is wrapped in function so as to easily pass it as a function pointer to pthread_create
    /*NOTE:
    You can't directly pass the lambda to pthread_create 
    without additional steps because pthread_create expects a 
    pointer to a function (void* (*)(void*)) as the thread's entry point.

    Lambda functions in C++ are not function pointers; they are objects (functors) 
    that can be called like functions but require some handling to be compatible 
    with C-style threading APIs like pthread_create.
    */
};

void* func1(void* args){
    thread_args* t = ((thread_args*)args);
    for(int i=t->low1;i<t->high1;i++){
        t->lambda(i);//function defined through lambda callled with its parameters
    }
    pthread_exit(NULL);
}
void* func2(void* args){
    thread_args* t=((thread_args*)args);
    for(int i=t->low1;i<t->high1;i++){
        for(int j=t->low2; j<t->high2;j++){
            t->lambda2(i,j);//needs to be done since the function is being provided as a parameter to parallel_for
        }
    }
    pthread_exit(NULL);
}

void thread_join(vector<pthread_t> &thread_ids,int numThreads){
    for(pthread_t &t: thread_ids){
        if(pthread_join(t,nullptr)<0){
            perror("pthread_join failed!");
            exit(1);
        }
    }
}


void parallel_for(int low, int high, std::function<void(int)> &&lambda, int numThreads){
    auto start=chrono::high_resolution_clock::now();
    if(numThreads<1){
        perror("Invalid number of threads!!");
        exit(1);
    }
    else if(low<0 || high<low){
        perror("Invalid low/high bounds");
        exit(1);
    }

    vector<pthread_t> thread_ids(numThreads);
    vector<thread_args> thread_args(numThreads);

    int chunk=(high-low)/numThreads;

    for(int i=0;i<numThreads;i++){
        int actual_high=low+(i+1)*chunk;
        if(i==(numThreads-1)) actual_high=high;//last thread will get all elements till the end (when num_elements_left<chunk)
        thread_args[i]={low+i*chunk,actual_high,lambda};
        if(pthread_create(&thread_ids[i],nullptr,func1,(void*)&thread_args[i])<0){
            perror("pthread_create failed!");
            exit(1);
        }
    }
   
    thread_join(thread_ids,numThreads);

    auto end=chrono::high_resolution_clock::now();
    auto time_elapsed=chrono::duration_cast<chrono::microseconds>(end-start);
    printf("Time elapsed for 1D loop: %ld μs\n",time_elapsed.count());
}

void parallel_for(int low1, int high1, int low2, int high2, std::function<void(int, int)> &&lambda, int numThreads){
    auto start=chrono::high_resolution_clock::now();
    if(numThreads<1){
        perror("Invalid number of threads!!");
        exit(1);
    }
    else if(low1<0 || low2<0 || high1<low1 || high2<low2){
        perror("Invalid low/high bounds");
        exit(1);
    }

    vector<pthread_t> thread_ids(numThreads);
    vector<thread_args> thread_args(numThreads);

    int chunk=(high1-low1)/numThreads;

    for(int i=0;i<numThreads;i++){
        int actual_high=low1+(i+1)*chunk;
        if(i==(numThreads-1)) actual_high=high1;

        thread_args[i]={.low1= low1+(i*chunk),.high1=actual_high , .low2=low2,.high2=high2,. lambda2=lambda };
        if(pthread_create(&thread_ids[i],nullptr,func2,(void*)&thread_args[i])<0){
            perror("pthread_create failed!");
            exit(1);
        }
    }
  
    thread_join(thread_ids,numThreads);//wait for thread_exit

    auto end=chrono::high_resolution_clock::now();
    auto time_elapsed=chrono::duration_cast<chrono::microseconds>(end-start);
    printf("Time elapsed for 2D loop: %ld μs\n",time_elapsed.count());
}