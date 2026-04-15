/*************************************************************
Title         :   Home automation using blynk
Description   :   To control light's brigntness with brightness,monitor temperature , monitor water level in the tank through blynk app
Pheripherals  :   Arduino UNO , Temperature system, LED, LDR module, Serial Tank, Blynk cloud, Blynk App.
 *************************************************************/


//#define BLYNK_TEMPLATE_ID "TMPL3acsbaa2H"
//#define BLYNK_TEMPLATE_NAME "Home automation"
//#define BLYNK_AUTH_TOKEN "hhz7mnzT8BaLOwC5iY6nYgCfERyM139a"

#define BLYNK_TEMPLATE_ID "TMPL3jIUU8h78"
#define BLYNK_TEMPLATE_NAME "Home automation"
#define BLYNK_AUTH_TOKEN "mESMUlgm0Iz9GgYDaLhPchKX-cHtFoUx"

//#define BLYNK_PRINT Serial

#include <SPI.h>
#include <Ethernet.h>
#include <BlynkSimpleEthernet.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#include "main.h"
#include "temperature_system.h"
#include "ldr.h"
#include "serial_tank.h"

//char ssid[] = "Not Available";
//char pass[] = "Drss@307";

char auth[] = BLYNK_AUTH_TOKEN;
bool heater_sw,inlet_sw,outlet_sw,cooler_sw;
unsigned int tank_volume;

BlynkTimer timer;

LiquidCrystal_I2C lcd(0x27, 16, 2); // set the LCD address to 0x27 for a 16 chars and 2 line display

// This function is called every time the Virtual Pin 0 state changes
/*To turn ON and OFF cooler based virtual PIN value*/
BLYNK_WRITE(COOLER_V_PIN)
{
  cooler_sw = param.asInt();
  if(cooler_sw)
  {
    cooler_control(ON);
    lcd.setCursor(8,0);
    lcd.print("CLR_ON ");
  }
  else
  {
    cooler_control(OFF);
    lcd.setCursor(8,0);
    lcd.print("CLR_OFF");
  }
  
}
/*To turn ON and OFF heater based virtual PIN value*/
BLYNK_WRITE(HEATER_V_PIN )
{
  heater_sw = param.asInt();
  if(heater_sw)
  {
    heater_control(ON);
    lcd.setCursor(8,0);
    lcd.print("HTR_ON ");
  }
  else
  {
    heater_control(OFF);
    lcd.setCursor(8,0);
    lcd.print("HTR_OFF");
  }
}
/*To turn ON and OFF inlet vale based virtual PIN value*/
BLYNK_WRITE(INLET_V_PIN)
{ //to read the status of the inlet button
  inlet_sw = param.asInt();
  if(inlet_sw)
  {
    //if button is on, turn on the inlet valve
    enable_inlet();
    lcd.setCursor(7,1);
    lcd.print("IN_FL_ON ");
  }
  else
  {
    disable_inlet();
    lcd.setCursor(7,1);
    lcd.print("IN_FL_OFF");
  }
}

/*To turn ON and OFF outlet value based virtual switch value*/
BLYNK_WRITE(OUTLET_V_PIN)
{
  outlet_sw = param.asInt();
  if(outlet_sw)
  {
    //if button is on, turn on the inlet valve
    enable_outlet();
    lcd.setCursor(7,1);
    lcd.print("OT_FL_ON ");
  }
  else
  {
    disable_outlet();
    lcd.setCursor(7,1);
    lcd.print("OT_FL_OFF");
  }
}

/* To display temperature and water volume as gauge on the Blynk App*/  
void update_temperature_reading()
{
  // You can send any value at any time.
  // Please don't send more that 10 values per second.
  Blynk.virtualWrite(TEMPERATURE_GAUGE,read_temperature());
  
}

//To turn off the heater if the temperature raises above 35 deg C
void handle_temp(void)
{
  if(read_temperature() > (float) 35 && heater_sw)
  {
    heater_sw=0;
    heater_control(OFF);
    Blynk.virtualWrite(HEATER_V_PIN , 0);
    lcd.setCursor(8,0);
    lcd.print("HTR_OFF");
  }
}

/*To control water volume above 2000ltrs*/
void handle_tank(void)
{
  //read the volume of the water and compre it with 2000 litre , if inlet valve is off then turn it on otherwise not
  if((tank_volume < 2000) && (inlet_sw == 0))
  {
    enable_inlet();
    inlet_sw = 1;
    //reflect the status of the switch on the blynk app
    Blynk.virtualWrite(INLET_V_PIN , 1);
    //print on CLCD
    lcd.setCursor(7,1);
    lcd.print("IN_FL_ON ");
  }
    //if tank is full, turn OFF the inlet
    //if volume is 3000 litres and the inlet valve is ON, then turn OFF the inlet valve
    if((tank_volume == 3000) && (inlet_sw == 1))
    {
      //inlet_sw = 0;                      
      disable_inlet();
      inlet_sw = 0;
      //reflect the status of the switch on the blynk app
      Blynk.virtualWrite(INLET_V_PIN , 0);
      //print on CLCD
      lcd.setCursor(7,1);
      lcd.print("IN_FL_OFF");


    }      
  

}


void setup(void)
{
  //INITIALIZE THE CLCD
  lcd.init();        // initialize clcd
  lcd.backlight();   //to on backlight in clcd
  lcd.clear();       //to clear the screen
  lcd.home();        //set cursor at initial position i.e., at (0,0)

  lcd.setCursor(0,0);       //set the cursor to location setCursor(col,row); 
  lcd.print("Home Automation");
  delay(1000);
  lcd.clear();
  lcd.setCursor(0,0);       
  lcd.print("T=");
  lcd.setCursor(0,1);       
  lcd.print("V=");
  Blynk.begin(BLYNK_AUTH_TOKEN);
  init_ldr();
  init_temperature_system();
  init_serial_tank();
  timer.setInterval(1000,update_temperature_reading);   //update temperature to the blynk app every one second

}
String temp;
void loop(void) 
{
  //read the value from ldr
      brightness_control();

      //read the temperature and convert into string and display it on the CLCD
      temp = String(read_temperature(),2);
      lcd.setCursor(2,0);
      lcd.print(temp);

      //read the volume and display it on CLCD
      tank_volume = volume();
      lcd.setCursor(2,1);
      lcd.print(tank_volume);

      Blynk.run();      //to connect the device continuously to the cloud
      timer.run();      //turn on the timer
      handle_temp();
      handle_tank();

}
