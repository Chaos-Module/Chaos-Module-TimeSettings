/* SPDX-License-Identifier: Apache-2.0 */
#include "cube_plugin.h"
enum { EDIT=1, COMPLETE=2 };
static const cube_calendar_host_v1 *api;
static int pending,error;
static int32_t activate(const cube_host_v1 *host) {
  if (!host || host->abi!=CUBE_ABI_V1 || host->size<sizeof(cube_calendar_host_v1) || !host->redraw) return -71;
  api=(const cube_calendar_host_v1*)host;pending=error=0;return 0;
}
static int32_t deactivate(void) {api=NULL;pending=error=0;return 0;}
static const char *title(uint32_t page) {(void)page;return "时间设置";}
static void format(char out[6],uint32_t a,uint32_t b,char separator) {
  out[0]='0'+a/10;out[1]='0'+a%10;out[2]=separator;out[3]='0'+b/10;out[4]='0'+b%10;out[5]=0;
}
static int32_t render(uint32_t page,const cube_ui_v1 *ui) {
  if (!api || page || !ui || ui->abi!=CUBE_ABI_V1 || !ui->row) return -22;
  if (ui->size>=sizeof(cube_page_layout_ui_v1)) ((const cube_page_layout_ui_v1*)ui)->configure_page(ui->owner,2,0);
  cube_datetime_v1 now;char value[6];
  int available=api->get_datetime && api->get_datetime(ui->owner,&now)==0;
  if (available) format(value,now.hour,now.minute,':');
  ui->row(ui->parent,"目前时间",available?value:"读取失败",0,CUBE_ROW_INFO);
  ui->row(ui->parent,"",NULL,2,CUBE_ROW_INFO|CUBE_ROW_GAP);
  ui->row(ui->parent,"设置时间",NULL,available?EDIT:0,available?CUBE_ROW_LINK:CUBE_ROW_INFO);
  if (error) ui->row(ui->parent,error==1?"输入无效":error==2?"键盘不可用":"设置失败",
      error==1?"请输入4位HHMM，如0928":error==2?"请启用键盘模块":"请重试",0,CUBE_ROW_INFO);
  return 0;
}
static int32_t event(uint32_t page,uint32_t action) {
  if (!api || page) return -22;
  if (action==EDIT) {
    cube_datetime_v1 now;if (!api->get_datetime || api->get_datetime(api->host.owner,&now)<0) return -5;
    uint8_t initial[4]={'0'+now.hour/10,'0'+now.hour%10,'0'+now.minute/10,'0'+now.minute%10};
    int status=api->host.request_numeric(api->host.owner,initial,4,COMPLETE);pending=status==0;error=status<0?2:0;
  } else if (action==COMPLETE) {
    if (!pending) return -22;pending=0;
    uint8_t input[CUBE_INPUT_BYTES+1];uint32_t state=0,value=0;
    int length=api->host.read_input(api->host.owner,input,sizeof(input),&state);
    if (state==CUBE_INPUT_CANCELLED) return 0;
    if (state!=CUBE_INPUT_ACCEPTED || length!=4 || cube_input_u32(input,4,0,9999,&value)<0
        || value/100>23 || value%100>59) error=1;
    else { int rc=api->set_time(api->host.owner,value/100,value%100);error=rc==-22?1:rc<0?3:0; }
  } else return -22;
  api->host.redraw(api->host.owner);return 0;
}
const cube_plugin_v1 cube_plugin={.size=sizeof(cube_plugin_v1),.magic=CUBE_DESCRIPTOR_MAGIC,.abi=CUBE_ABI_V1,.id="time_settings",.page_count=1,
  .activate=activate,.deactivate=deactivate,.title=title,.render=render,.event=event};
