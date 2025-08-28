This was tested on a 6.12.30 XENOMAI 4 kernel and on a Nitrogen6X

You can use these commands as follow to test the code:

    evl net -ei lo

    ./evl_udp -R -a 127.0.0.1&
    
    ./evl_udp -S -a 127.0.0.1

