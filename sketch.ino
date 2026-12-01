// FNRW - Cordoba lab08 template, four assigned tasks.
// Set REVERSE to 1 for the second experiment.
#define REVERSE 0
struct TaskInfo {
 const char *name; uint32_t C,T; UBaseType_t prio;
 volatile uint32_t runs,worst,misses;
};
TaskInfo tasks[]={
 {"cars",3,6,REVERSE?1:4,0,0,0},
 {"button",3,10,REVERSE?2:3,0,0,0},
 {"lights",1,15,REVERSE?3:2,0,0,0},
 {"report",2,20,REVERSE?4:1,0,0,0}
};
const int N=sizeof(tasks)/sizeof(tasks[0]);
SemaphoreHandle_t screenLock;
uint32_t loopsPerMs=0;
void busyWork(uint32_t ms){
 for(volatile uint32_t i=0;i<ms*loopsPerMs;i++){}
}
void periodic(void *param){
 TaskInfo *t=(TaskInfo*)param;
 TickType_t release=xTaskGetTickCount();
 for(;;){
  vTaskDelayUntil(&release,pdMS_TO_TICKS(t->T));
  busyWork(t->C);
  uint32_t resp=(xTaskGetTickCount()-release)*portTICK_PERIOD_MS;
  t->runs++;
  if(resp>t->worst)t->worst=resp;
  if(resp>t->T)t->misses++;
 }
}
void reporter(void *param){
 for(;;){
  vTaskDelay(pdMS_TO_TICKS(2000));
  xSemaphoreTake(screenLock,portMAX_DELAY);
  Serial.printf("---- t = %lu ms ----\n",millis());
  for(int i=0;i<N;i++)
   Serial.printf("%-10s C=%2lu T=%3lu prio=%u runs=%4lu worst=%3lu ms misses=%lu\n",tasks[i].name,tasks[i].C,tasks[i].T,(unsigned)tasks[i].prio,tasks[i].runs,tasks[i].worst,tasks[i].misses);
  xSemaphoreGive(screenLock);
 }
}
void setup(){
 Serial.begin(115200);
 screenLock=xSemaphoreCreateMutex();
 uint32_t start=millis(),count=0;
 while(millis()-start<100){
  for(volatile uint32_t i=0;i<1000;i++){}
  count+=1000;
 }
 loopsPerMs=count/100;
 if(loopsPerMs==0)loopsPerMs=1;
 Serial.printf("FNRW mode=%s tick=%u ms\n",REVERSE?"REVERSE":"RM",(unsigned)portTICK_PERIOD_MS);
 Serial.printf("calibration: %lu loops per ms\n",loopsPerMs);
 for(int i=0;i<N;i++)
  xTaskCreatePinnedToCore(periodic,tasks[i].name,4096,&tasks[i],tasks[i].prio,NULL,1);
 xTaskCreatePinnedToCore(reporter,"stats",4096,NULL,0,NULL,1);
}
void loop(){vTaskDelay(portMAX_DELAY);}
