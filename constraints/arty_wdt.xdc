# Den LED0 Red sang khi Watchdog phat ngat (wdt_irq)
set_property -dict { PACKAGE_PIN G6 IOSTANDARD LVCMOS33 } [get_ports { wdt_irq_led }];

# Den LED1 Red nhay khi Watchdog phat xung Reset (wdt_rst_out)
set_property -dict { PACKAGE_PIN G3 IOSTANDARD LVCMOS33 } [get_ports { wdt_rst_led }];