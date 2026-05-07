#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <ncurses.h>
#include <locale.h>
#include <stdlib.h>
#include <math.h>
#include "zinchukTUI.h"

struct __TUI_instance_t  __TUI_instance;

int uslen(const char* string){
  int i = 0;
  const char* ptr = string;
  while(*ptr){ if((*ptr++ & 0xC0) != 0x80) i++;}
  return i;
}

char* readline(char* ptr, struct file_varible_t* var){
  char* p = ptr;
  char* s = ptr;
  
  while(*s == ' ' || *s == '\n') s++;
  
  var->name = s;
  p = s;
  
  while(*p != ' ' && *p != '='){
    if(*p == '\n' || *p == '\0'){ var->name = 0; return p; }
    p++;
  }
  *p=0;
  s=++p;
  while(*s == ' ' || *s == '=') s++;
  
  while(*p != 0 && *p != '\n') p++;
  
  var->data = s;
  *p = 0;
  return p;
}

void clearZeros(char* str){
  int i = strlen(str);
  while(--i>0){
    if(str[i] != '0') break;
    if(str[i-1] == ','){
      str[i-1] = 0;
      str[i] = 0;
      break;
    }
    str[i] = 0;
  }
}

int initTUI(){
  setlocale(LC_ALL,"uk_UA.UTF-8");
  initscr();
  idlok(stdscr, TRUE);
  scrollok(stdscr, TRUE);
  start_color();
  raw();
  noecho();
  curs_set(0);
  keypad(stdscr,TRUE);
  init_pair(1,COLOR_RED,COLOR_BLACK);
  return 0;
}

int endTUI(){
  endwin();
  return 0;
}

void refreshTUI(){
  __TUI_instance.OnDraw();
}

double fileVarToDouble(struct file_varible_t* var){
  double value;
  char* check;
  value = strtod(var->data,&check);
  if(*check) value = NAN;
  return value;
}

void menuCreate(struct menu_t* menu,char* name){
  menu->name = name;
  menu->width = 40;
  menu->elements = 0;
  menu->list = malloc(0);
  menu->selected = 0;
  menu->quit = 0;
  menu->entered = 0;
  menu->checkValidity = 0;
  menu->error = 0;
}

void menuOnDraw(){
  erase();
  struct menu_t* menu = __TUI_instance._handler.menu;
  memset((void*)menu->buffer,'=', menu->width);
  menu->buffer[menu->width] = 0;
  mvprintw(0,3+menu->width/2-strlen(menu->name)/4,"%s",menu->name);
  mvprintw(1, 3, "%s", menu->buffer);
  memset(menu->buffer,' ',menu->width);
  for(int i = 0; i <=menu->elements;i++) mvprintw(2+i, 3, "%s", menu->buffer);
  for(int i = 0; i < menu->elements;i++){
    menu->list[i].OnDraw(&menu->list[i],2+i,3,menu->width,
    (i==menu->selected?MES_SELECTED|(menu->entered?MES_ENTERED:0):0));
  }
  if(menu->error){
    attron(COLOR_PAIR(1));
    mvprintw(2+menu->elements, 3+menu->width/2-uslen(menu->error)/2,"%s",menu->error);
    attroff(COLOR_PAIR(1));
  }
  memset((void*)menu->buffer,'-', menu->width);
  mvprintw(3+menu->elements,3,"%s",menu->buffer);
  refresh();
}

int menuOnInput(int input){
  struct menu_t* menu = __TUI_instance._handler.menu;
  if(menu->entered){
    menu->list[menu->selected].OnInput(&menu->list[menu->selected],input);  
  }else{
    switch(input){
      case KEY_UP: if(menu->selected > 0) menu->selected--; break;
      case KEY_DOWN: if(menu->selected+1 < menu->elements) menu->selected++; break;
      case KEY_RETURN:
      case KEY_RIGHT:
      case KEY_ENTER: if(menu->list[menu->selected].OnEnter) menu->list[menu->selected].OnEnter(&menu->list[menu->selected]); break;
    }
  }
  return !menu->quit;
}

void menuSetValidityCheck(struct menu_t* menu, char (*function)(struct menu_t*)){
  menu->checkValidity = function;
}

void menuSet(struct menu_t* menu){
  __TUI_instance.OnDraw = menuOnDraw;
  __TUI_instance.OnInput = menuOnInput;
  __TUI_instance._handler.menu = menu;
  if(menu->checkValidity) menu->checkValidity(menu);
  erase();
}

void menuPushElement(struct menu_t* menu, struct menu_element_t element){
  menu->elements++;
  menu->list = realloc(menu->list,menu->elements*sizeof(struct menu_element_t));
  menu->list[menu->elements-1] = element;
}

void menuClear(struct menu_t *menu){
  menu->elements = 0;
  menu->list = realloc(menu->list,0);
  menu->selected = 0;
  menu->entered = 0;
}

void viewTableCreate(struct table_t* table, struct menu_t *menu, int (*rows)()){
  table->backmenu = menu;
  table->rows = rows;
  table->columns = malloc(0);
  table->position = 0;
  table->selected = -1;
  table->column_count = 0;
  table->width = 1;
  table->OnDraw = viewTableOnDraw;
  table->OnInput = viewTableOnInput;
}

void editTableCreate(struct table_t* table, struct menu_t *menu, int (*rows)()){
  viewTableCreate(table,menu,rows);
  table->OnInput = editTableOnInput;
}


void tablePushColumn(struct table_t *table, struct table_column_t column){
  table->column_count++;
  table->columns = realloc(table->columns,table->column_count*sizeof(struct table_column_t));
  table->columns[table->column_count-1] = column;
  table->width+=column.width+1;
}


void tableOnDraw(){
  __TUI_instance._handler.table->OnDraw();
}

void viewTableOnDraw(){
  erase();
  struct table_t* table = __TUI_instance._handler.table;
  int spaceleft,x;
  getmaxyx(stdscr,spaceleft,x);
  x = table->rows();
  move(0,0);
  memset(table->buffer,'*', table->width);
  table->buffer[table->width] = 0;
  if(table->position == 0){
    int sx = 0;
    printw("%s\n*",table->buffer);
    for(int i = 0; i < table->column_count;i++){
      mvaddch(1, sx, '*');
      sx++;
      mvprintw(1,sx+(table->columns[i].width/2-uslen(table->columns[i].name)/2),"%s",table->columns[i].name);
      sx+=table->columns[i].width;
    }
    mvaddch(1, sx, '*');
    printw("\n%s\n",table->buffer);
    memset(table->buffer,'-', table->width);
    printw("%s\n",table->buffer);
    spaceleft -= 4;
  }
  memset(table->buffer,'-', table->width);
  table->buffer[0] = '+';
  table->buffer[table->width-1] = '+';
  for(int i = table->position;i < x;i++){
    spaceleft -=2;
    for(int c = 0; c < table->column_count;c++){
      printw("|");
      table->columns[c].print(&table->columns[c],table,i);
    }
    printw("|\n%s\n",table->buffer);
    if(spaceleft < 3) break;
  }
  
}

int tableOnInput(int input){
  return __TUI_instance._handler.table->OnInput(input);
}

int viewTableOnInput(int input){
  struct table_t* table = __TUI_instance._handler.table;
  int spaceleft,x;
  getmaxyx(stdscr,spaceleft,x);
  spaceleft/=2;
  spaceleft-=3;
  x = table->rows();
  switch(input){
    case 'q':
    case KEY_ESC:
      menuSet(table->backmenu);
    break;
    case KEY_UP:
      if(table->position > 0) table->position--;
    break;
    case KEY_DOWN:
      if(table->position+spaceleft < x) table->position++;
    break;
    default:
      table->position+=spaceleft;
      if(table->position > x-spaceleft) table->position = x-spaceleft;
      if(table->position < 0) table->position = 0;
    break;
  }
  return 1;
}

int editTableOnInput(int input){
  struct table_t* table = __TUI_instance._handler.table;
  int spaceleft,x;
  getmaxyx(stdscr,spaceleft,x);
  spaceleft/=2;
  spaceleft-=3;
  x = table->rows();
  switch(input){
    case 'q':
    case KEY_ESC:
      menuSet(table->backmenu);
    break;
    case KEY_UP:
      if(table->selected > 0) table->selected--;
      //if(table->position > table->selected) table->position = table->selected;
    break;
    case KEY_DOWN:
      //if(table->selected < x-1) table->selected++;
      //if(table->position+spaceleft > table->selected) table->position = table->selected+spaceleft;
    break;
    default:
    break;
  }
  return 1;
}


void tableSet(struct table_t* table){
  __TUI_instance.OnDraw = tableOnDraw;
  __TUI_instance.OnInput = tableOnInput;
  table->position = 0;
  __TUI_instance._handler.table = table;
  erase();
}


void matrixTableCreate(struct matrixTable_t *table, struct menu_t *menu, int (*rows)(), int (*columns)(),
                       double (*matrix)(int x,int y),void (*matrixSet)(int x, int y, double v)){
  table->columns = columns;
  table->rows = rows;
  table->matrix = matrix;
  table->matrixSet = matrixSet;
  table->cx = 0;
  table->cy = 0;
  table->entered = 0;
  table->maxprecision = 7;
  table->backmenu = menu;
  memset(table->inputBuffer,0,10);
}

void matrixTableOnDraw(){
  erase();
  struct matrixTable_t* table = __TUI_instance._handler.matrix;
  int sly,slx;
  getmaxyx(stdscr,sly,slx);
  move(0,0);
  int r = table->rows();
  int c = table->columns();
  double (*A)(int x, int y) = table->matrix;
  int shx = 0;
  if(r>1){
      shx+=8;
  }
  int w = shx+(c*10);
  int tsx;
  if(w > slx){
    w=slx;
    if(shx)w-=shx; 
    w=((w/10-1)*10);
    if(shx)w+=shx; 
  }
  char buf[256];
  if(c>1){
    sly-=2;
    memset(buf,'*',w); 
    buf[w] = 0;
    addstr(buf);
    addch('\n');
    tsx = w;
    if(shx){
       addstr("*      *");
       tsx-=shx;
    }
    for(int i=0;i<c;i++){
      tsx-=10;
      if(tsx<0) break;
      printw("%9d*",table->px+i+1);
    }
    addch('\n');
    addstr(buf);
  }
  memset(buf,'*', shx);
  memset(buf+shx,'-', w-shx);
  buf[w-1] = '+';
  buf[w] = 0;
  sly--;
  if(c==1){
    addstr(buf);
  }
  int l10;
  for(int y = table->py; y < r;y++){
    sly-=2;
    if(sly<0)break;
    addch('\n');
    tsx = w;
    if(r>1){
      printw("*%6d*",y+1);
      tsx -= shx;
    }
    for(int x = table->px; x < c;x++){
      tsx-=10;
      if(tsx<0) break;
      l10 = log10(fabs(A(x,y)+0.0001));
      l10 = l10>0?l10+1:1;
      if(table->cx == x && table->cy == y){
        attron(A_UNDERLINE);
      }
      if(table->cx == x && table->cy == y && table->entered){
        attron(A_REVERSE);
        printw("%-19s|",table->inputBuffer);
        attroff(A_REVERSE);
        tsx-=10;
        x++;
      }else{
        if(l10 >8) printw("%9.2e|",A(x,y));
        else printw("%*.*lf|",9,l10<7?(7-l10>table->maxprecision?table->maxprecision:7-l10):0,A(x,y));
      }
      attroff(A_UNDERLINE);
    }
    addch('\n');
    addstr(buf);
  }
  refresh();
}

int matrixTableOnInput(int input){
  struct matrixTable_t* table = __TUI_instance._handler.matrix;
  char* check=0;
  double r;
  int sly,slx;
  getmaxyx(stdscr,sly,slx);
  if(table->columns()>1){
    sly-=2;
  }
  sly/=2;
  if(table->rows()>1){
    slx-=8;
  }
  slx= slx/10-1;
  if(table->entered){
    if(input == '.') input = ',';
    switch(input){
      case '0': case '1':
      case '2': case '3':
      case '4': case '5':
      case '6': case '7':
      case '8': case '9':
      case ',': case '-': 
          if(strlen(table->inputBuffer)<19) table->inputBuffer[strlen(table->inputBuffer)] = input;
      break;
      case KEY_BACKSPACE:
      case KEY_BACKSPACE_ALT:
        if(strlen(table->inputBuffer)) table->inputBuffer[strlen(table->inputBuffer)-1] = 0;
      break;
      case KEY_RETURN:
      case KEY_ENTER:
        r = strtod(table->inputBuffer,&check);
        if(!(*check) && r != NAN){
           table->matrixSet(table->cx,table->cy,r);
        }
        table->entered = 0;
      break;
      case KEY_ESC:
      case 'q':
        table->entered = 0;
      break;
    }
    return 1; 
  }
  switch(input){
    case KEY_ENTER:
    case KEY_RETURN:
      memset(table->inputBuffer,0,20);      
      sprintf(table->inputBuffer,"%.20fl",table->matrix(table->cx,table->cy));
      table->inputBuffer[19] = 0;
      clearZeros(table->inputBuffer);
      table->entered = 1;
    break;
    case 'q':
    case KEY_ESC:
      menuSet(table->backmenu);
    break;
    case KEY_LEFT:
      if(table->cx > 0) table->cx--;
      if(table->cx < table->px) table->px = table->cx;
    break;
    case KEY_RIGHT:
      if(table->cx+1 < table->columns()) table->cx++;
      if(table->cx >= table->px+slx) table->px = table->cx-slx+1;
    break;
    case KEY_UP:
      if(table->cy > 0) table->cy--;
      if(table->cy < table->py) table->py = table->cy;
    break;
    case KEY_DOWN:
      if(table->cy+1 < table->rows()) table->cy++;
      if(table->cy >= table->py+sly-2) table->py = table->cy-sly+2;
    break;
  }

  return 1;
}

void matrixTableSet(struct matrixTable_t *table){
  if(table->columns() > 0 && table->rows() > 0){
  __TUI_instance.OnDraw = matrixTableOnDraw;
  __TUI_instance.OnInput = matrixTableOnInput;
  __TUI_instance._handler.matrix = table;
  table->cx = 0;
  table->cy = 0;
  table->px = 0;
  table->py = 0;
  erase();
  }  
}



struct menu_element_t textElementCreate(char* text){
  struct menu_element_t element;
  element.name = text;
  element.OnDraw = textElementOnDraw;
  element.OnEnter = 0;
  element.OnInput = 0;
  element.type = MET_TEXT;
  return element;
}

struct menu_element_t quitButtonCreate(char* text){
  struct menu_element_t element = textElementCreate(text);
  element.OnEnter = quitButtonOnEnter;
  return element;
}

struct menu_element_t actionButtonCreate(char* text, void (*onClick)(void*),void* params){
  struct menu_element_t element = textElementCreate(text);
  element.OnEnter = actionButtonOnEnter;
  element.data.action = onClick;
  element.p_void = params;
  return element;
}

struct menu_element_t menuSelectButtonCreate(char* text, struct menu_t* menu){
  struct menu_element_t element = textElementCreate(text);
  element.data.menuPointer = menu;  
  element.OnEnter = menuSelectButtonOnEnter;
  return element;
}

struct menu_element_t tableSelectButtonCreate(char* text, struct table_t* table){
  struct menu_element_t element = textElementCreate(text);
  element.data.tablePointer = table;  
  element.OnEnter = tableSelectButtonOnEnter;
  return element;
}


struct menu_element_t fieldIntCreate(char* text, int* value){
  struct menu_element_t element;
  element.OnDraw = fieldOnDraw;
  element.OnEnter = fieldOnEnter;
  element.OnInput = fieldOnInput;
  element.data.fielddata.value.p_i32 = value;
  element.type = MET_FIELDINT;
  element.name = text;
  return element;
}

struct menu_element_t fieldStringCreate(char* text, char* buffer){
  struct menu_element_t element;
  element.OnDraw = fieldOnDraw;
  element.OnEnter = fieldOnEnter;
  element.OnInput = stringFieldOnInput;
  element.data.fielddata.value.p_str = buffer;
  element.type = MET_FIELDSTRING;
  element.name = text;
  return element;
}


struct menu_element_t fieldDoubleCreate(char* text, double* value, int precision){
  struct menu_element_t element;
  element.OnDraw = fieldOnDraw;
  element.OnEnter = fieldOnEnter;
  element.OnInput = fieldOnInput;
  element.data.fielddata.value.p_f64 = value;
  element.data.fielddata.precision = precision;
  element.type = MET_FIELDDOUBLE;
  element.name = text;
  return element;
}



struct menu_element_t varibleTextCreate(char* text, double(*value)(), int precision){
  struct menu_element_t element;
  element.OnDraw = varibleOnDraw;
  element.OnEnter = 0;
  element.OnInput = 0;
  element.data.fielddata.value.f_f64 = value;
  element.data.fielddata.precision = precision;
  element.type = MET_VARIBLEDOUBLE;
  element.name = text;
  return element;
}

struct table_column_t viewColumnCreate(char *name, int width, int precision, double (*function)(int)){
  struct table_column_t column;
  column.name = name;
  column.type = TCT_VIEW;
  column.print = viewColumnPrint;
  column.setValue = 0;
  column.width = width;
  column.precision = precision;
  column.function.f_f64 = function;
  return column;
}
struct table_column_t stringColumnCreate(char *name, int width, const char* (*function)(int)){
  struct table_column_t column = viewColumnCreate(name,width,0,0);
  column.print = stringColumnPrint;
  column.function.f_str = function;
  return column;
}

struct file_t fileCreate(){
  struct file_t file;
  file.data = 0;
  file.size = 0;
  file.varcount = 0;
  file.varibles = malloc(0);
  return file;
}

void fileRead(struct file_t *file, char *path){
  if(file->data) free(file->data);
  file->varibles = realloc(file->varibles,0);
  file->varcount = 0;
  FILE* fp = fopen(path,"r");
  fseek(fp, 0L, SEEK_END);
  file->size = ftell(fp);
  rewind(fp);
  file->data = malloc(file->size+128);
  fread(file->data, file->size, 1, fp);
  file->data[file->size] = 0;
  fclose(fp);


  char* term = "\0\n;";
  char* vterm = " =";
  char* p = file->data;
  int i = 0;
  int c = file->data[0];
  struct file_varible_t v;

  while(p-file->data < file->size){
    p = readline(p, &v);
    if(v.name && v.data){
      file->varcount++;
      file->varibles = realloc(file->varibles,file->varcount*sizeof(struct file_varible_t));
      file->varibles[file->varcount-1] = v;
    }
    p++;
  }
  
}

void textElementOnDraw(struct menu_element_t* element, int y, int x, int w, int state){
  if(state & MES_SELECTED) attron(A_REVERSE);
  mvprintw(y,x+w/2-strlen(element->name)/4,"%s",element->name);
  attroff(A_REVERSE);
}

void fieldOnDraw(struct menu_element_t* element, int y, int x, int w, int state){
  struct menu_t* menu = __TUI_instance._handler.menu;
  if(state & MES_SELECTED) attron(A_REVERSE);
  char buf[256];
  memset(buf,0,w+2);
  if(state & MES_ENTERED){
    char* check = 0;
    switch(element->type & MET_FIELDMASK){
      case MET_FIELDINT: strtol(menu->inputbuffer,&check,0);break;
      case MET_FIELDDOUBLE:strtod(menu->inputbuffer,&check);break;
    }
    if(check) if(*check) attron(COLOR_PAIR(1));
    sprintf(buf, "%s=%s",element->name,menu->inputbuffer);
    mvprintw(y, x,"%s",buf);
    attroff(COLOR_PAIR(1));
  }else{
    switch (element->type & MET_FIELDMASK) {
      case MET_FIELDINT: sprintf(buf,"%s=%d",element->name,*element->data.fielddata.value.p_i32); break;
      case MET_FIELDDOUBLE:sprintf(buf,"%s=%.*lf",element->name,element->data.fielddata.precision,*element->data.fielddata.value.p_f64);break;
      case MET_FIELDSTRING: sprintf(buf,"%s=%s",element->name,element->data.fielddata.value.p_str); break;
    }
    mvprintw(y, x+(w-uslen(buf))/2,"%s",buf);
  }
  attroff(A_REVERSE);
}

void varibleOnDraw(struct menu_element_t* element, int y, int x, int w, int state){
  if(state & MES_SELECTED) attron(A_REVERSE);
  if(log10(fabs(element->data.fielddata.value.f_f64()))>(w-uslen(element->name))){
    mvprintw(y, x, "%s:%*.*e",element->name,w-uslen(element->name)-1,w-uslen(element->name)-8,element->data.fielddata.value.f_f64());
  }else
  mvprintw(y,x, "%s:%*.*lf", element->name,w-uslen(element->name)-1,
           element->data.fielddata.precision,
           element->data.fielddata.value.f_f64());
  attroff(A_REVERSE);
}

void viewColumnPrint(struct table_column_t *column, struct table_t* table, int i){
  double f = column->function.f_f64(i);
  int l = log10(fabs(f))+1.001;
  l = l > 0 ? l : 1;
  if(table->selected == i) attron(A_UNDERLINE);
  if(column->precision){
    if(column->width-1-column->precision < l){
      if(column->width > l){
        int p = (int)(column->width-l-2);
        p = p > 0 ? p : 0;
        printw("%*.*lf",column->width,p,f);
        attroff(A_UNDERLINE);
        return;
      }
    }
  }
  if (column->width <= l) {
    printw("%*.*e",column->width,column->width-7,f);
    attroff(A_UNDERLINE);
    return;
  }
  printw("%*.*lf",column->width,column->precision,f);
  attroff(A_UNDERLINE);
}

void stringColumnPrint(struct table_column_t *column, struct table_t* table, int i){
  const char* f = column->function.f_str(i);
  if(table->selected == i) attron(A_UNDERLINE);
  printw("%-*s",column->width+((int)strlen(f)-uslen(f)),f);
  attroff(A_UNDERLINE);
}

void quitButtonOnEnter(struct menu_element_t* element){
  __TUI_instance._handler.menu->quit = 1;
}

void actionButtonOnEnter(struct menu_element_t *element){
  if(element->data.action) element->data.action(element->p_void);
}

void menuSelectButtonOnEnter(struct menu_element_t* element){
  menuSet(element->data.menuPointer);
}

void tableSelectButtonOnEnter(struct menu_element_t* element){
  if(__TUI_instance._handler.menu->checkValidity)
    if(!__TUI_instance._handler.menu->checkValidity(__TUI_instance._handler.menu)){ __TUI_instance.OnDraw();  return; }
  if(element->data.tablePointer->rows() > 0) tableSet(element->data.tablePointer);
}

void fieldOnEnter(struct menu_element_t* element){
  struct menu_t* menu = __TUI_instance._handler.menu;
  menu->entered = 1;
  memset(menu->inputbuffer, 0, 256);
  switch (element->type & MET_FIELDMASK) {
    case MET_FIELDINT: sprintf(menu->inputbuffer,"%d",*element->data.fielddata.value.p_i32); break;
    case MET_FIELDDOUBLE:sprintf(menu->inputbuffer, "%.*lf", element->data.fielddata.precision,*element->data.fielddata.value.p_f64);break;
    case MET_FIELDSTRING: strcpy(menu->inputbuffer, element->data.fielddata.value.p_str); break;
  }
}

void fieldOnInput(struct menu_element_t* element, int input){
  struct menu_t* menu = __TUI_instance._handler.menu;
  char* check = 0;
  int i32;
  double f64;
  switch(input){
    case '0': case '1':
    case '2': case '3':
    case '4': case '5':
    case '6': case '7':
    case '8': case '9':
    case ',': case '-': menu->inputbuffer[strlen(menu->inputbuffer)] = input;break;
    case '.': menu->inputbuffer[strlen(menu->inputbuffer)] = ',';break;
    case KEY_ESC: menu->entered = 0; break;
    case KEY_BACKSPACE:
    case KEY_BACKSPACE_ALT:
      if(strlen(menu->inputbuffer)) menu->inputbuffer[strlen(menu->inputbuffer)-1] = 0;
    break;
    case KEY_RETURN:
    case KEY_ENTER:
      switch (element->type & MET_FIELDMASK) {
        case MET_FIELDINT:
          strtol(menu->inputbuffer,&check,0);
          if(!(*check)) *element->data.fielddata.value.p_i32 = strtol(menu->inputbuffer,&check,0);
          menu->entered = 0;
        break;
        case MET_FIELDDOUBLE:
          strtod(menu->inputbuffer,&check);
          if(!(*check)) *element->data.fielddata.value.p_f64 = strtod(menu->inputbuffer,&check);
          menu->entered = 0;
        break;
      }
      if(menu->checkValidity) menu->checkValidity(menu);
    break;
  }
}
void stringFieldOnInput(struct menu_element_t* element, int input){
  struct menu_t* menu = __TUI_instance._handler.menu;
  switch(input){
    case KEY_BACKSPACE:
    case KEY_BACKSPACE_ALT:
      if(strlen(menu->inputbuffer)) menu->inputbuffer[strlen(menu->inputbuffer)-1] = 0;
    break;
    case KEY_LEFT:
    case KEY_RIGHT:
    case KEY_UP:
    case KEY_DOWN:
    break;
    case KEY_RETURN:
    case KEY_ENTER:
    strcpy(element->data.fielddata.value.p_str,menu->inputbuffer);
    menu->entered = 0; 
    break;
    case KEY_ESC: menu->entered = 0; break;
    default: menu->inputbuffer[strlen(menu->inputbuffer)] = input; break;
  }
}

int loop(){
  __TUI_instance.OnDraw();
  int input = getch();
  return __TUI_instance.OnInput(input);
}
