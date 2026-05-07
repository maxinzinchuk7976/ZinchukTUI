#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "zinchukTUI.h"

int n = 10;
char Mname[256] = "Головне меню";
double x0 = 0, xn = 10, dx = 1;
double* A;
struct menu_t mainMenu, menu1, menu2;
struct table_t table;
struct matrixTable_t matrix;
struct file_t file;
  
double A_matrix(int x, int y){
  return A[y*25+x];
}

void A_matrixSet(int x, int y,double v){
  A[y*25+x] = v;
}


int A_rows(){
  return 25;
}

int A_columns(){
  return 25;
}


char CheckValidityMenu1(struct menu_t* menu){
  return 1;
}

char CheckValidityMenu2(struct menu_t* menu){
  return 1;
}

int rows(){
  return file.varcount;
}

double funcX(double x){
    return (0.25*pow(x-25.0,2))+(pow(x+25.0,3)/100.0)+1;
}

double FfuncX(double x){
  return 0.03*pow(x,2)+2*x+6.25;
}

double Nfunc(int i){
  return i+1;
}
double Xfunc(int i){
  return x0+(dx*i);
}

double func(int i){
  return funcX(Xfunc(i));
}

double Ffunc(int i){
  return FfuncX(Xfunc(i));
}

double deltafunc(int i){
  return (funcX(Xfunc(i))-funcX(Xfunc(i-1)))/dx;
}

void doubleN(void* a){
  n*=(int)a;
  dx/=(int)a;
}

double dxfunc(){
  return dx;
}

const char* parity(int i){
  return i&1 ? "Парне" : "Не парне"; 
}

const char* name(int i){
  return file.varibles[i].name;
}

const char* data(int i){
  return file.varibles[i].data;
}


void recreateMenu1(void* p){
  menuClear(&menu1);
  
  menuPushElement(&menu1, textElementCreate(file.data));
  menuPushElement(&menu1, menuSelectButtonCreate("Повернутись",&mainMenu));
  menuSet(&menu1);
}


void changeMatrix(void* table){
  for(int i = 0; i < 25;i++){
    A[(i*8)%17+(i*9)%8] += A[i];
    A[(i*8)%17+(i*9)%8+1] += A[i];
  }
  
}


void showMatrix(void* table){
  matrixTableSet(table);
}

int main(int argc, char** argv){
  initTUI();

  A = calloc(625,sizeof(double));

  for(int i = 0; i < 625;i++){
    A[i] = i*i+i;
  }

  file = fileCreate();
  fileRead(&file,"input.txt");

  matrixTableCreate(&matrix, &mainMenu, A_rows, A_columns,A_matrix,A_matrixSet);
  matrix.maxprecision = 0;
  
  viewTableCreate(&table, &mainMenu, rows);
  tablePushColumn(&table, viewColumnCreate("N", 8, 0, Nfunc));
  tablePushColumn(&table, stringColumnCreate("Назва", 24, name));
  tablePushColumn(&table, stringColumnCreate("Значення", 24, data));

  menuCreate(&mainMenu, Mname);
  menuPushElement(&mainMenu, actionButtonCreate("Перший метод вводу",recreateMenu1,0)); 
  menuPushElement(&mainMenu, menuSelectButtonCreate("Другий метод вводу",&menu2));
  menuPushElement(&mainMenu, varibleTextCreate("Теперішній ΔX", dxfunc,-1));
  menuPushElement(&mainMenu, actionButtonCreate("Подвоїти N", doubleN,(void*)3));
  menuPushElement(&mainMenu, actionButtonCreate("Вививести матрицю", showMatrix,&matrix));
  menuPushElement(&mainMenu, actionButtonCreate("Змінити матрицю", changeMatrix,&matrix));
  menuPushElement(&mainMenu, quitButtonCreate("Вийти"));


  menuCreate(&menu1, "Перший метод вводу");
  menuSetValidityCheck(&menu1, CheckValidityMenu1);

  menuCreate(&menu2, "Другий метод вводу");
  menuPushElement(&menu2, fieldIntCreate("X₀",&file.varcount));  
  menuPushElement(&menu2, fieldDoubleCreate("Xₙ",&xn,4));  
  menuPushElement(&menu2, fieldDoubleCreate("ΔX",&dx,8));  
  menuPushElement(&menu2, fieldStringCreate("Назва",Mname));  
  menuPushElement(&menu2, tableSelectButtonCreate("Створити таблицю", &table));
  menuPushElement(&menu2, menuSelectButtonCreate("Повернутись",&mainMenu));  
  menuSetValidityCheck(&menu2, CheckValidityMenu2);


  
  menuSet(&mainMenu);
  while(loop());
  return endTUI();
}
