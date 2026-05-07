#ifndef _H_ZINCHUK_TUI_
#define _H_ZINCHUK_TUI_

#define __MENU_WIDTH 35

#define KEY_RETURN          10
#define KEY_ESC             27
#define KEY_BACKSPACE_ALT   127
#define KEY_SCROLL_DOWN     258
#define KEY_SCROLL_UP       259

#define MET_TEXT            0x01
#define MET_FIELDINT        0x02
#define MET_FIELDDOUBLE     0x04
#define MET_FIELDSTRING     0x20
#define MET_FIELDMASK       0x26
#define MET_VARIBLEINT      0x08
#define MET_VARIBLEDOUBLE   0x10
#define MET_VARIBLEMASK     0x18 

#define MES_SELECTED        0x01
#define MES_ENTERED         0x02

#define TCT_VIEW            0x01
#define TCT_EDITABLE        0x02

#define RS_ROW_SELECTED     0x01
#define RS_COLOMN_SELECTED  0x02
  
struct menu_t;

union var_pointer_t{
  double* p_f64;
  int*    p_i32;
  char*   p_str;
  double (*f_f64)();
};

struct field_data_t{
  int precision;
  union var_pointer_t value;
};

union menu_element_data_t{
  struct menu_t* menuPointer;
  struct table_t* tablePointer;
  struct field_data_t fielddata;
  void(*action)(void*);
};

struct menu_element_t{
  char* name;
  char type;
  void* p_void;
  union menu_element_data_t data;
  void (*OnDraw)(struct menu_element_t* element, int y, int x, int w, int state);
  void (*OnEnter)(struct menu_element_t* element);
  void (*OnInput)(struct menu_element_t* element, int input);
};

struct menu_t{
  const char* name;
  struct menu_element_t* list;
  unsigned char elements;
  unsigned char width;
  unsigned char selected;

  char (*checkValidity)(struct menu_t* menu);
  
  char buffer[256];
  char inputbuffer[256];
  const char* error;
  char quit, entered;
};

union table_column_function_t {
  double (*f_f64)(int i);
  const char* (*f_str)(int i);
};

struct table_column_t{
  char* name;
  char width;
  int precision;
  int type;
  union table_column_function_t function;
  int (*setValue)(int i, double value);
  void (*print)(struct table_column_t* column,struct table_t* table, int i);
};

struct matrixTable_t{
   struct menu_t* backmenu;
   double(*matrix)(int x, int y);
   void(*matrixSet)(int x, int y,double value);
   char entered;
   char maxprecision;
   int cx;
   int cy;
   int px;
   int py;
   int (*rows)();
   int (*columns)();
   char inputBuffer[256];
};

struct table_t{
  struct table_column_t* columns;
  int column_count;
  int width;
  int position;
  int selected;
  int state;
  struct menu_t* backmenu;
  int (*rows)();
  void (*OnDraw)();
  int (*OnInput)(int input);
  char buffer[256];
};

struct file_varible_t{
  const char* name;
  const char* data;
};

struct file_t{
  char* data;
  int size;
  struct file_varible_t* varibles;
  int varcount;
};

union __TUI_handler_t{
  struct menu_t* menu;
  struct table_t* table;
  struct matrixTable_t* matrix;
};


struct __TUI_instance_t{
  union __TUI_handler_t _handler;
  void (*OnDraw)();
  int (*OnInput)(int input);
};


void menuCreate(struct menu_t* menu, char* name);
void menuOnDraw();
int  menuOnInput(int input);
void menuSetValidityCheck(struct menu_t* menu, char (*fuction)(struct menu_t* menu));
void menuSet(struct menu_t* menu);
void menuPushElement(struct menu_t* menu, struct menu_element_t element);
void menuClear(struct menu_t* menu);

void matrixTableCreate(struct matrixTable_t* table, struct menu_t* menu, int (*rows)(),int (*columns)(),
                       double (*matrix)(int x, int y), void (*matrixSet)(int x, int y, double value));
void matrixTableSetMatrix(struct matrixTable_t* table, double* matrix);
int  matrixTableOnInput(int input);
void matrixTableOnDraw();
void matrixTableSet(struct matrixTable_t* table);

void viewTableCreate(struct table_t* table, struct menu_t* menu, int (*rows)());
void editTableCreate(struct table_t* table, struct menu_t* menu, int (*rows)());
void tableOnDraw();
void viewTableOnDraw();
int  tableOnInput(int input);
int  viewTableOnInput(int input);
int  editTableOnInput(int input);
void tablePushColumn(struct table_t* table, struct table_column_t column);
void tableSet(struct table_t* table);



struct menu_element_t textElementCreate(char* text);
struct menu_element_t quitButtonCreate(char* text);
struct menu_element_t actionButtonCreate(char* text, void(*onClick)(void*),void* args);
struct menu_element_t menuSelectButtonCreate(char* text, struct menu_t* menu);
struct menu_element_t tableSelectButtonCreate(char* text, struct table_t* table);
struct menu_element_t fieldIntCreate(char*name, int* value);
struct menu_element_t fieldStringCreate(char*name, char* buffer);
struct menu_element_t fieldDoubleCreate(char*name, double* value, int precision);
struct menu_element_t varibleTextCreate(char*name, double(*value)(), int precision);

struct table_column_t viewColumnCreate(char*name, int width, int precision, double(*function)(int i));
struct table_column_t stringColumnCreate(char*name, int width,const char*(*function)(int i));

struct file_t fileCreate();

void fileRead(struct file_t* file, char* path);

void textElementOnDraw(struct menu_element_t* element, int y, int x, int w, int state);
void fieldOnDraw(struct menu_element_t* element, int y, int x, int w, int state);
void varibleOnDraw(struct menu_element_t* element, int y, int x, int w, int state);

void viewColumnPrint(struct table_column_t* column, struct table_t* table, int i);
void stringColumnPrint(struct table_column_t* column, struct table_t* table, int i);


void menuSelectButtonOnEnter(struct menu_element_t* element);
void tableSelectButtonOnEnter(struct menu_element_t* element);
void quitButtonOnEnter(struct menu_element_t* element);
void actionButtonOnEnter(struct menu_element_t* element);
void fieldOnEnter(struct menu_element_t* element);

void fieldOnInput(struct menu_element_t* element, int input);
void stringFieldOnInput(struct menu_element_t* element, int input);

double fileVarToDouble(struct file_varible_t* var);

int initTUI();
void refreshTUI();
int endTUI();

int loop();



#endif
