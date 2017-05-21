#Introduction 
TODO: Give a short introduction of your project. Let this section explain the objectives or the motivation behind this project. 

#Getting Started
TODO: Guide users through getting your code up and running on their own system. In this section you can talk about:
1.	Installation process
2.	Software dependencies
3.	Latest releases
4.	API references

Usage:

3DProcess -i <in_file_name_pattern> -g <gamma> -f <weigh_factor_r [weigh_factor_g weigh_factor_b]> 
	[-ol <output_directory_for_left_files> -or <output_directory_for_right_files]

	in_file_name_pattern specifies the files to be processed. The files names are assumed to be <file_pattern>_l.sgi and <file_pattern>_r.sgi

	weigh_factor: one value (equal for all components) or three values

	output_directories (optional). Specifies the output directories. Default is directory for input files.
	Output file name will be <output_directory[left|right]>\<original_file_name>_p.<original_file_extension>

The program can accept only SGI files as input (*.rgb or *.sgi) stored as verbatim (not RLE). 

#Build and Test
TODO: Describe and show how to build your code and run the tests. 

Input files are located in .\In directory. The file names are File_####_l.sgi and File_####_r.sgi. Gamma is 2.3 and weigh factor is the same (0.03) for all components. 

	3DProcess -i .\In\File_*.sgi -g 2.3 -f 0.03

The result files will be stored in .\In\ directory and they will be named File_####_l_p.sgi and File_####_r_p.sgi

For the output to be in a different directory, use -o option
	
	3DProcess -i .\In\File_*.sgi -g 2.3 -f 0.03 -o .\Out\

For different weigh factor for each channel:
	
	3DProcess -i .\In\File_*.sgi -g 2.3 -f 0.03 0.04 0.02 -o .\Out\

where weigh factor for red is 0.03, the one for blue is 0.04 and the one for green is 0.02

Notes: 
1. If a path contains a file or directory name that has a space in it, that path must be put between quotes.
Ex: c:\My Documents\File_* shoud be used as -i "C:\My Documents\File_*". If such a file name ist to be used for -o parameter, omit the final \. Use -o "C:\My Documents".	

2. The usage of / instead of \ in the path should be avoided.

