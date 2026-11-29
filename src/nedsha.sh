#!/bin/bash
# git log -1 --format="%H" >nedsha.txt
git log --pretty=format:'%h' -n 1 >nedsha.txt
