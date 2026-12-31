#include "api.h"
__attribute__((section(".start"))) void _start(API*a,char*arg){
 char log[2048];int n=a->read("C:\\Doors\\System32\\boot.log",log,1900);if(n<0||n>1800)n=0;log[n]=0;
 char t[8];a->timestr(t);scat(log,"Boot at ",2048);scat(log,t,2048);scat(log,"\n",2048);
 a->write("C:\\Doors\\System32\\boot.log",log,slen(log),0);
 for(;;)a->sleep(5000);}
