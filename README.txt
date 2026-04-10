Author Name: Kaitlynn Felty

How to Compile Lab:
1. Extract submitted tar.gz file using command 'tar -xzvf lab5.tar.gz'
2. run 'cd lab5 at the command line to change into lab5 directory
3. run 'make' at the command line
4. run './shell' at the command line

How To Run Program:
5. you will see the prompt "COMMAND->"
6. Enter commands as you would in a normal Linux shell such as 'ls', 'pwd', 'cat filename', 'date' 'cd directory'
7. To exit shell, press Ctrl + D at the prompt.

Commands that do not exist will print an error message.

Additional features added:
1. Enter 'r' to re-execute recent command
2. Enter 'r x' where x is the first letter of the previous command to run most recent comman starting with that letter.
Example: if you ran 'ls' then 'pwd' then 'date' then ran 'r', 'r p', 'r z' expected output for 'r' would be date, 'r p' would be pwd and 'r z' would print error message since no command starts with z.
3. Entering Ctrl C would list the Command history in numbered list. Only 10 most recent commands are displayed in order. Blank lines or or invalid 'r x' such as 'r z' are ignored in the list.
Lab 5 Additional features:
1. once executed the shell generates a history file named felty.21.history
2. after execution run "ls" in the command line and verify the history file is there
3. run "cat felty.21.history" to verify the file contents. The file should contain the commands that were prompted in the shell
