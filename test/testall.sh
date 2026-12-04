#!/bin/bash
for file in ./test_*
do
  # test_*.c are sources, only run the executables
  if [ ! -x "$file" ] || [ -d "$file" ]; then
    continue
  fi
  $file
  if [ "$?" != "0" ]; then
  echo "$file failed"
    exit 1
  fi
done

echo ""
echo '--------------------------------'
echo "     Ned Tests All Passed"
echo '--------------------------------'
