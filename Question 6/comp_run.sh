#!/bin/bash

gcc -I../auxiliary main.c ../auxiliary/aux.c -o exec && ./exec
