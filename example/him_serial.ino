#include <him_log.h>
#include "Arduino.h"



struct custom_rx_data_s {
    volatile bool cont;
    uint8_t irq_counter;
} custom_rx_data = {0};

static void irq_callback_rx_custom(uint8_t value, void* data)
{
    struct custom_rx_data_s * p_custom_rx_data = (struct custom_rx_data_s *)data;

    if (value == '\n') {
        p_custom_rx_data->cont = true;
        him_logd("\n\n");
    } else {
        him_logd("*");
    }

    p_custom_rx_data->irq_counter++;
}



struct custom_tx_data_s {
    volatile uint8_t value;
    uint8_t irq_counter;
} custom_tx_data = {0};

static int irq_callback_tx_custom(void* data)
{
    struct custom_tx_data_s * p_custom_tx_data = (struct custom_tx_data_s *)data;

    int value = p_custom_tx_data->value;

    if (value >= 'A' && value <= 'Z') {
        value = value - 'A' + 'a';
    } else if (value >= 'a' && value <= 'z') {
        value = value - 'a' + 'A';
    } else if (value == ' ') {
        value = '_';
    } else if (value == '\n') {
        value = '\n';
    } else {
        value = -1;
    }

    p_custom_tx_data->value = 0;
    p_custom_tx_data->irq_counter++;

    him_serial_tx_irq_disable();

    return value;
}

void custom_write(char value)
{
    // wait a while to make sure previous transaction has ended
    delay(20);      

    // store the character in the custom struct
    custom_tx_data.value = value;

    // trigger the interrupt manually, because the transfer is idle
    him_serial_tx_irq_enable();
}






void setup() {
  // opens serial port, sets data rate to 57600 bps
  // this internally calls him_serial_init()
  // and enables the default rx and tx implementation
  him_log_init(9600);
}


int section_current = 1;
int section_next = 1;
const int section_max = 6;


void loop() {

    if( section_current == 1) {
        him_logd("Section 1 - Introduction\n");
        him_logd("========================\n");
        him_logd("\n");
        him_logd("The him_serial library is a replacement for the standard 'Serial' build-in functionality.\n");
        him_logd("The 'Serial' implementation provides functionality to send and receive data via the\n");
        him_logd("serial UART port of the Arduino device. The only disadvantage is IMHO the missing flexibilility\n");
        him_logd("to override the send and receive interrupts with custom interrupt function.\n");
        him_logd("\n");
        him_logd("When there is no need to implement an custom interrupt function, please use the 'Serial' class!\n");
        him_logd("It provides all you need. It supports up to 4 UART ports and is also compatible with a wide range\n");
        him_logd("of ARV microcontroller devices.\n");
        him_logd("\n");
        him_logd("The him_serial library instead is only tested on the standard serial port of the ATMega328p,\n");
        him_logd("which is just the default microcontroller on most Arduino Boards.\n");
        him_logd("\n");
        him_logd("The him_serial library provides a default implementation to send charcters. It is just a simple character write function\n");
        him_logd("but in conjunction with the him_log library a sophisticated logging functionality can be provided.\n");
        him_logd("\n");
        him_logd("On the receive path it implementes a default interface similar to the the standard 'Serial' class..\n");
        him_logd("I guess you will be able to seamless used this in your main loop function of your Arduino project.\n");
        him_logd("\n");
        him_logd("But additionally the him_serial library enables an option to replace this interface by your custon code by\n");
        him_logd("calling your custom interrupt function.\n");
        him_logd("This is especially usefull when you are going to implement your own interrupt driven interpretation\n");
        him_logd("of incomming data or if you are going to manipulate your send data.\n");
        him_logd("\n");
        him_logd("To demonstrat the charcater send path the him_log library needs to be compiled to use the\n");
        him_logd("him_serial library. This can be done in by setting the according define in the him_log_config.h file.\n");
        him_logd("\n");
        him_logd("This example will guide you through the internal implementation and how to implement your own\n");
        him_logd("custom interrupt function.\n");
        him_logd("Please inspect the source code of this example when executing it and and you are stepping through\n");
        him_logd("the following sections in parallel\n");
        him_logd("\n");

    } else if (section_current == 2) {

        him_logd("Section %d - General\n", section_current);
        him_logd("===================\n");
        him_logd("\n");
        him_logd("The him_serial library internally instanciates a static global object which implements the functionality.\n");
        him_logd("The functional interface is encapsulated in just some simple defines.\n");
        him_logd("\n");
        him_logd("General functions:\n");
        him_logd(" - him_serial_init(baudrate)\n");
        him_logd("    - initialization of the main serial port with given baudrate and default configuration (8N1)\n");
        him_logd(" - him_serial_init_ex(baudrate,config)\n");
        him_logd("    - initialization of the main serial port with given baudrate and configuration\n");
        him_logd("\n");
        him_logd("The default rx and tx implementation is directly started internally when calling init()\n");
        him_logd("\n");

    } else if (section_current == 3) {

        him_logd("Section %d - Default TX implementation\n", section_current);
        him_logd("=====================================\n");
        him_logd("\n");
        him_logd("For the defaul tx implementation the static object implements an internal ringbuffer. You can access the \n");
        him_logd("ring buffer from within the main loop of your application.\n");
        him_logd("A write function just inserts the according character into a ringbuffer. Within the UART interrupt function \n");
        him_logd("the next available character is removed from the ringbuffer buffer and passed to the hardware. The UART hardware\n");
        him_logd("always triggers an interrupt as soon as the hardware is able to send a new charater. So the ringbuffer content\n");
        him_logd("is send till it is empty in the background of your application. In case the ringbuffer is full the write function\n");
        him_logd("blocks till there is free space\n");
        him_logd("\n");
        him_logd("To save codespace the default tx implementation can be completely disabled at compile time\n");
        him_logd("using the define HIM_SERIAL_TX_ENABLE define in him_serial_config.h when not needed.\n");
        him_logd("You can also tweak the compile size by changing the default ringbuffer size.\n");
        him_logd("\n");
        him_logd("Default tx user interface:\n");
        him_logd(" - him_serial_tx_begin()           - enabled default serial transmit functinality\n");
        him_logd(" - him_serial_tx_end()             - disabled serial transmit functinality\n");
        him_logd(" - him_serial_availableforwrite()  - checks if the ringbuffer has free space (usually not needed)\n");
        him_logd(" - him_serial_write(value)         - inserts a new character into the ring buffer (blocks when necessary)\n");
        him_logd(" - him_serial_flush()              - clears the content of the ringbuffer \n");
        him_logd("\n");

    } else if (section_current == 4) {

        him_logd("Section %d - Default RX implementation\n", section_current);
        him_logd("=====================================\n");
        him_logd("\n");
        him_logd("The default rx implementation exactly works the other way around. Every incomming character triggers.\n");
        him_logd("an interrupt which stores the received character into a ringbuffer. The ringbuffer be checked or read.\n");
        him_logd("by the according functions outside interrupt context within your application.\n");
        him_logd("\n");
        him_logd("To save codespace the default rx implementation can be completely disabled at compile time\n");
        him_logd("using the define HIM_SERIAL_RX_ENABLE in him_serial_config.h when not needed\n");
        him_logd("You can also tweak the compile size by changing the default ringbuffer size.\n");
        him_logd("\n");
        him_logd("Default rx user interface:\n");
        him_logd(" - him_serial_rx_begin()           - enabled default serial receive functinality\n");
        him_logd(" - him_serial_rx_end()             - disabled serial receive functinality\n");
        him_logd(" - him_serial_available()          - checks if a new character is available within the ringbuffer\n");
        him_logd(" - him_serial_read()               - removed the most recent character from the the ringbuffer\n");
        him_logd(" - him_serial_peek()               - returns the most recent character from the the ringbuffer without removing\n");
        him_logd("\n");

    } else if (section_current == 5) {

        him_logd("Section %d - Custom TX implementation\n", section_current);
        him_logd("====================================\n");
        him_logd("\n");
        him_logd("For a custom tx implementation an according callback funtion and a custom data pointer needs to be registered.\n");
        him_logd("This is done by a special begin function which expects the according custom parameters. The registered\n");
        him_logd("callback function is executed within the interrupt context before the character is inserted into the hardware.\n");
        him_logd("The tx callback function looks like this:\n");
        him_logd("\n");
        him_logd("  int irq_callback_tx_function(void* data)\n");
        him_logd("\n");
        him_logd("The custom void data pointer might represent a pointer to the context of your implementation. Your function needs to\n");
        him_logd("extract the character from your custom context, maybe modify it and simply return the character.\n");
        him_logd("Every positive return value is passed to the hardware. Negative return values are ignored.\n");
        him_logd("\n");
        him_logd("Since the tx interrupt is called every time the send register of the UART port is empty, additional functions\n");
        him_logd("are provided to enable and disable the tx interrupt to avoid unnecessary interrupt calls when no data is available to send.\n");
        him_logd("\n");
        him_logd("The complete function set to implement your custom send functionality:\n");
        him_logd(" - him_serial_tx_begin_custom(func,data) - registers custom callbackfunction and data pointer and enables transmit functionality\n");
        him_logd(" - him_serial_tx_end()                   - disabled serial transmit functinality\n");
        him_logd(" - him_serial_tx_irq_enable()            - enables transmit irq\n");
        him_logd(" - him_serial_tx_irq_disable()           - disables transmit irq\n");
        him_logd(" - him_serial_tx_irq_is_enabled()        - checks if transmit interrupt is enabled\n");
        him_logd("\n");

    } else if (section_current == 6) {

        him_logd("Section %d - Custom TX example\n", section_current);
        him_logd("====================================\n");
        him_logd("\n");
        him_logd("A simple example is provided now.\n");
        him_logd("Please also have a look at the sourcecode ... \n");
        him_logd("\n");
        him_logd("Now we are registering the custom interrupt callback function and a pointer to a custom context data structure.\n");
        him_logd("\n");
        him_logd("Every time we are calling the custom_write() function, the character is stored in the custom context. Additionally.\n");
        him_logd("the tx interrupt is enabled. As soon as the tx interrupt is triggered, the custom interrupt callback function is executed.\n");
        him_logd("It removes the stored character from the custom context and converts all capital letters are into small letters\n");
        him_logd("and vice versa. Afterwards the functions returns the converted letter to be send out via the UART port.\n");
        him_logd("This is just an example for demonstration purposes. But this way maybe a custom data encryption can be implemented\n");
        him_logd("to protect the data on the serial interface.\n");
        him_logd("\n");
        him_logd("Now let't send a 'Custom Text'\n");
        him_logd("\n");

        him_serial_tx_end();
        him_serial_tx_begin_custom(irq_callback_tx_custom, &custom_tx_data);

        custom_write('C');
        custom_write('u');
        custom_write('s');
        custom_write('t');
        custom_write('o');
        custom_write('m');
        custom_write(' ');
        custom_write('T');
        custom_write('e');
        custom_write('x');
        custom_write('t');
        custom_write('\n');
        custom_write('\n');

        him_serial_tx_end();
        him_serial_tx_begin();

        him_logd("We have switched back to the default implementation. Regular logging works again.\n");
        him_logd("\n");
        him_logd("As you can see the default functionality was temprarily replaced by the custom implementation.\n");
        him_logd("We entered the custom tx irq function %d times.\n", custom_tx_data.irq_counter);
        him_logd("\n");

    } else if (section_current == 7) {

        him_logd("Section %d - Custom RX implementation\n", section_current);
        him_logd("====================================\n");
        him_logd("\n");
        him_logd("Registering a custom tx implementation works the same way as described above by a special rx begin function.\n");
        him_logd("The registered callback function is executed within the interrupt context when a new character is received.\n");
        him_logd("The rx callback function looks like this:\n");
        him_logd("\n");
        him_logd("  void irq_callback_rx_function(uint8_t character, void* data)\n");
        him_logd("\n");
        him_logd("As you can see this function is called with the received charcater as parameter and your custom void data pointer.\n");
        him_logd("This data pointer also represents a pointer to the context of your implementation.\n");
        him_logd("Your function can handle the received character and may pass it into your context data structur.\n");
        him_logd("Since the interrupt is only triggerd when a new character is received a additional mechanism to enable and disable\n");
        him_logd("the interrupt is not needed.\n");
        him_logd("\n");
        him_logd("The complete function set to implement your custom receive functionality is just:\n");
        him_logd(" - him_serial_rx_begin_custom(func,data) - registers custom callbackfunction and data pointer and enables receive functionality\n");
        him_logd(" - him_serial_rx_end()                   - disabled serial receive functinality\n");
        him_logd("\n");

    } else if (section_current == 8) {

        him_logd("Section %d - Custom RX example\n", section_current);
        him_logd("====================================\n");
        him_logd("\n");
        him_logd("A simple example is provided now.\n");
        him_logd("Please also have a look at the sourcecode ... \n");
        him_logd("\n");
        him_logd("Now we are registering the custom interrupt callback function and a pointer to a custom context data structure.\n");

        him_serial_rx_end();
        him_serial_rx_begin_custom(irq_callback_rx_custom, &custom_rx_data);

        him_logd("Within the interrupt callback function every received chartacter is checked and a '*' is echoed.\n");
        him_logd("As soon as you press ENTRER a continue flag within the custom context is set to true.\n");
        him_logd("We are polling for this continbue flag and continue the application as soon as it is set.\n");
        him_logd("\n");
        him_logd("Just enter some text and confirm with enter to see the functionality.\n");
        him_logd("\n");

        while (!custom_rx_data.cont);

        him_serial_rx_end();
        him_serial_rx_begin();

        him_logd("We switched back to the default implementation.\n");
        him_logd("\n");
        him_logd("As you can see the default functionality was temprarily replaced by the custom implementation.\n");
        him_logd("The number of '*' shall represent the number of your key presses.\n");
        him_logd("We entered the custom rx irq functions %d times.\n", custom_rx_data.irq_counter);
        him_logd("\n");

    } else if (section_current == 9) {

        him_logd("That's all Folks\n");
        him_logd("================\n");
        him_logd("\n");
        him_logd("Have fun using the him_serial library.\n");
        him_logd(";-)\n");
        him_logd("\n");

        him_logd("Bests\n");
        him_logd("\n");
        him_logd("Sven\n");
        him_logd("\n");
        him_logd("\n");

        section_current++;
    }

    
    if(section_current < 9) {
        him_logd("Press ENTER to continue");

        while(section_current == section_next) {
            while(him_serial_available() > 0) {
                if (him_serial_read() == '\n') {
                    section_next++;
                    break;
                }
            }
            delay(100);
        }
        section_current = section_next;


        him_logd("\n\n\n");
    }

}
