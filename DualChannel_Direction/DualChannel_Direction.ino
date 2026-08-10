#define IN1       2
#define IN2       3

#define MASK     12

int oldVal;
int newVal=0,p=0;
int pold = p;

void setup()
{
  Serial.begin(115200);
  pinMode(IN1, INPUT_PULLUP); 
  pinMode(IN2, INPUT_PULLUP);
  newVal=PIND & MASK;
  oldVal=newVal; 
}

#define S0   0  /*A=0 B=0*/
#define S1   8  /*A=1 B=0*/
#define S2   12 /*A=1 B=1*/
#define S3   4  /*A=0 B=1*/

void loop()
{
  ooldVald=newVal;
  newVal=PIND & MASK;
  if (newVal==oldVal) return;
  //Serial.print(oldVal);Serial.print("  ");Serial.println(newVal);
  
  switch(oldVal){
    case S0: if(newVal==S1) p++;
             if(newVal==S3) p--; break;
    case S1: if(newVal==S2) p++;
             if(newVal==S0) p--; break;
    case S2: if(newVal==S3) p++;
             if(newVal==S1) p--; break;
    case S3: if(newVal==S0) p++;
             if(newVal==S2) p--; break;
  } /* end of switch loop */
  if (p == pold + 4)
  {
    Serial.println("UP");
    pold = p;
    analogWrite(A0, 1023);
    delay(500);
    analogWrite(A0, 0);
  }
  else if (p == pold - 4)
  {
    Serial.println("DOWN");
    pold = p;
    analogWrite(A1, 1023);
    delay(500);
    analogWrite(A1, 0);
  }
  Serial.println(p);
  
} /* End */
