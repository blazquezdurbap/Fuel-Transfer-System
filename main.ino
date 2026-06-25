unsigned char seg_code[10] = {
    0b00111111,  // 0
    0b00000110,  // 1
    0b01011011,  // 2
    0b01001111,  // 3
    0b01100110,  // 4
    0b01101101,  // 5
    0b01111101,  // 6
    0b00000111,  // 7
    0b01111111,  // 8
    0b01101111,  // 9
};

// Set of variables
int rightTankAdc;
int leftTankAdc;
int rightLevel;
int leftLevel;
long rightMass;
long leftMass;
long signedMassDiff;
unsigned int massDiff;
unsigned int rightPattern;
unsigned int leftPattern;

volatile unsigned int display_value = 0; // So we can use it in the interrupt

int offset_value1 = 20; 
// Timer 1 finsihes counting -> uC has to leave stop doing everything and look for the timer -> time lost of 8us -> final interval time of 1.508ms -> value of 90.7º
// We use and offset value to increase the initial time
int offset_value2 = 22;
int offset_value3 = 140;
int offset_value4 = 140;

void setup()
{
	// Set pins C0 and C1 as inputs, disable pull-up resistors
	DDRC  &= ~((1 << PC0) | (1 << PC1)); 
	PORTC &= ~((1 << PC0) | (1 << PC1)); 

	// Set pins D0, D2, D3, D4 as outputs (PD0 = Servo, PD2=Data, PD3=Clk, PD4=Strobe)
	DDRD |= 0b00011101;
	
	// PD0 starts at HIGH
	PORTD |= (1<<PD0);

	// ADC Setup: AVCC ref, right-justify (keep 10 bits)
	ADMUX = 0b01000000; 
	// Enable A/D converter and set PRESCALER = 128
	ADCSRA = 0b10000111; 
	
	// PB0=DATA, PB1=CLK, PB2=STB
	DDRB |= 0b00000111;
	
	// PC2-PC5 as outputs for digit selects
	DDRC |= (1 << PC2) | (1 << PC3) | (1 << PC4) | (1 << PC5);
	
	// All digit pins HIGH = all digits OFF (active LOW for CC)
	PORTC |= (1 << PC2) | (1 << PC3) | (1 << PC4) | (1 << PC5);

	// Timer1 Setup
	TCCR1A = 0x00;        // Normal mode operation
	TCCR1B = (1 << CS11); // PRESCALER = 8
   
	// For an interval of 1.5ms
	TCNT1H = 62536 / 256; 
	TCNT1L = 62536 % 256;
   
	// Enable Timer1 Overflow Interrupt
	TIMSK1 |= (1 << TOIE1);
   
	// Allow global interrupts directly via Status Register
	SREG |= (1 << 7); 
}

// Function to shift exactly 10 bits (no latching)
void shift10Bits(unsigned int data)
{
	for (int i = 0; i < 10; i++)
	{
		if (data & (1U << i)) 
		{
			PORTD |=  (1 << PD2); // Data HIGH
		}
		else
		{
			PORTD &= ~(1 << PD2); // Data LOW
		}
      
		// Clock pulse
		PORTD |=  (1 << PD3);  // Clock high
		PORTD &= ~(1 << PD3);  // Clock low
	}
}

void shiftOut(unsigned char data)
{
    PORTB &= ~(1 << PB2); // STB low: begin transaction

    for (char i = 7; i >= 0; i--)  // Beacuse A is connected at Q0
    {        // MSB first
        if (data & (1 << i))
            PORTB |= (1 << PB0); // DATA high
        else
            PORTB &= ~(1 << PB0); // DATA low
   
	// Clock signal
        PORTB |= (1 << PB1);
        PORTB &= ~(1 << PB1);
    }

    PORTB |= (1 << PB2); // STB high: latch data
}

void loop()
{
    // Extract digits from display_value (0-6000)
    unsigned char digits[4];
    digits[0] = (display_value / 1000) % 10;
    digits[1] = (display_value / 100)  % 10;
    digits[2] = (display_value / 10)   % 10;
    digits[3] = (display_value / 1)    % 10;

    for (unsigned char d = 0; d < 4; d++) 
    {
        // 1. Blank all digits
        PORTC |= (1 << PC2) | (1 << PC3) | (1 << PC4) | (1 << PC5);
        // 2. Shift out segment data
        shiftOut(seg_code[digits[d]]);
        // 3. Enable this digit
        PORTC &= ~(1 << (PC2 + d));
        // 4. Hold for persistence of vision
        for (volatile unsigned int delay = 0; delay < 500; delay++);
    }
}

// We are going to read values and display them when the whole interval has occurred, that is, every LOW + HIGH iteration
ISR(TIMER1_OVF_vect)
{
      if (PIND &  (1 << PD0))  // Servo is at HIGH
      {
	   PORTD &= ~(1<<PD0); // Put servo LOW
	   TCNT1H = 25536/256;
	   TCNT1L = 25536%256; // Time interval of 20ms for LOW

	   // --- Read Right Tank (AD0) ---
	   ADMUX = 0b01000000; // Select AN0
	   ADCSRA |= (1 << ADSC); 
	   while((ADCSRA & (1 << ADSC)) != 0); 
	   rightTankAdc = ADCL + (ADCH * 256); 
	   
	   // --- Read Left Tank (AD1) ---
	   ADMUX = 0b01000001; // Select AN1
	   ADCSRA |= (1 << ADSC); 
	   while((ADCSRA & (1 << ADSC)) != 0); 
	   leftTankAdc = ADCL + (ADCH * 256);
	   
	   // --- Convert to 0-10 Scale ---
	   rightLevel = (rightTankAdc * 10) / 1023;
	   leftLevel  = (leftTankAdc * 10) / 1023;
	   
	    // --- Convert to 0-6000 Scale ---
	   rightMass= ((long)rightTankAdc * 6000) / 1023;
	   leftMass = ((long)leftTankAdc * 6000) / 1023;
	   
	   // --- Calculate sign to move servo ---
	   signedMassDiff  = rightMass - leftMass;
	   
	   // --- Calculate absolute difference for display) ---
		if (leftMass > rightMass) 
		{
			massDiff = leftMass - rightMass;
		} 
		else 
		{
			massDiff = rightMass - leftMass;
		}
	   
	   display_value = massDiff;

	   // --- Generate 10-Bit Patterns ---
	   rightPattern = (1U << rightLevel) - 1; 
	   leftPattern  = (1U << leftLevel) - 1;
	   
	   // --- Shift Data to Displays ---
	   
	   // Set Strobe LOW
	   PORTD &= ~(1 << PD4); 

	   // Send the first 10 bits (Left Tank)
	   shift10Bits(leftPattern);
	   
	   // Send the next 10 bits (Right Tank) 
	   shift10Bits(rightPattern);

	   // Set Strobe HIGH
	   PORTD |= (1 << PD4);
      }
      else
      {
	 PORTD |= (1<<PD0);  // Put servo HIGH
	 if (signedMassDiff  >= -200 && signedMassDiff <= 200) // Insignificant massDiff
	 {
	    TCNT1H = (62536 + offset_value1) / 256;
	    TCNT1L = (62536 + offset_value1) % 256; // Servo at 90º for an interval of 1.5ms
	 }
	 else if (signedMassDiff >= 1000) // Saturation mass at right tank
	 {
	    TCNT1H = (64536 + offset_value2) / 256;
	    TCNT1L = (64536 + offset_value2) % 256; // Servo at 0º so that max crossfeed to the left (interval of 0.5ms)
	 }
	 else if (signedMassDiff <= -1000) // Saturation mass at left tank
	 {
	    TCNT1H = 60536/256;
	    TCNT1L = 60536%256; // Servo at 180º so that max crossfeed to the right (interval of 2.5ms)
	 }
	 else if (signedMassDiff  > 200 && signedMassDiff < 1000) // Significant mass excess at the right tank
	 {
	    TCNT1H = (offset_value3 + 62536 + ((signedMassDiff - 200) * (64536-62536)) / (1000-200)) / 256; // Interpolation between 200 and 1000kg and between initial timer value of 62536 and 64536
	    TCNT1L = (offset_value3 + 62536 + ((signedMassDiff - 200) * (64536-62536)) / (1000-200)) % 256; // Servo turning proportionally to the left
	 }
	 else if (signedMassDiff  < -200 && signedMassDiff > -1000) // Significant mass excess at the left tank
	 {
	    TCNT1H = (offset_value4 + 62536 + ((signedMassDiff + 200) * (60536-62536)) / (-1000+200)) / 256; // Interpolation between -200 and -1000kg and between initial timer value of 62536 and 60536
	    TCNT1L = (offset_value4 + 62536 + ((signedMassDiff + 200) * (60536-62536)) / (-1000+200)) % 256; // Servo turning proportionally to the right
	}
      }
}