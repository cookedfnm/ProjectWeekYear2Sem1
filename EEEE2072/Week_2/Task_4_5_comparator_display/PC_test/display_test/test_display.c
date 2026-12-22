#include "display.h"
#include <stdio.h>
#include <string.h>
static int fails;
#define CHK(c,m) do{ if(!(c)){printf("FAIL %s\n",m);fails++;} }while(0)
/* mimic the new-reading path without hardware: use the keys + render only */
extern void test_reading(float f,float v);
int main(void){
 char a[17],b[17],lg[48];
 Display_ResetState(); Display_RenderLines(a,b);
 CHK(!strcmp(a,"v= --.-- m/s    "),"idle l1"); CHK(!strncmp(b,"No target  m/s",14),"idle l2");
 test_reading(321.7f,4.58f); Display_RenderLines(a,b);
 CHK(!strncmp(a,"v=4.58 m/s",10),"speed"); CHK(!strncmp(b,"f=321.7Hz m/s",13),"freq");
 Display_HandleKey(DISPLAY_KEY_NEXT); Display_RenderLines(a,b); CHK(!strncmp(a,"v=16.49 km/h",12),"kmh");
 Display_HandleKey(DISPLAY_KEY_NEXT); Display_RenderLines(a,b); CHK(!strncmp(a,"v=10.25 mph",11),"mph");
 CHK(Display_ConvertSpeed(10,DISPLAY_UNIT_KMH)>35.99f && Display_ConvertSpeed(10,DISPLAY_UNIT_KMH)<36.01f,"conv");
 Display_HandleKey(DISPLAY_KEY_SELECT); Display_RenderLines(a,b); CHK(!strncmp(a,"MENU 1/5",8),"menu");
 Display_HandleKey(DISPLAY_KEY_NEXT);Display_HandleKey(DISPLAY_KEY_NEXT);Display_HandleKey(DISPLAY_KEY_SELECT);
 Display_HandleKey(DISPLAY_KEY_NEXT); Display_RenderLines(a,b); CHK(!strncmp(b,"< 10 km/h >",11),"limit10");
 Display_HandleKey(DISPLAY_KEY_SELECT); Display_HandleKey(DISPLAY_KEY_BACK);
 test_reading(321.7f,4.58f); Display_RenderLines(a,b); CHK(!strncmp(b,"OVER 10 km/h!",13),"over");
 test_reading(0,0); Display_RenderLines(a,b); CHK(!strncmp(a,"v= --.--",8),"noTarget");
 Display_FormatLog(lg,48,321.7f,4.58f); CHK(!strncmp(lg,"f=321.7 Hz v=4.58 m/s",21),"log");
 printf(fails?"FAILED\n":"ALL PASSED\n"); return fails;}
