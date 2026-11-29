#!/bin/bash
# git log -1 --format="%H" >NedSha.txt
git log --pretty=format:'%h' -n 1 >NedSha.txt
