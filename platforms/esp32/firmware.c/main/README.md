# Firmware:

```plaintext

    main.c
    ======
        app_main()
            app_init()
                xQueueCreate()
                xEventGroupCreate()
                    vQueueDelete()
                xTaskCreate()
                    app_relay_task() 
                    app_inverter_task()
                    app_communication_task()


        
```

