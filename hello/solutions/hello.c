/*
 * Copyright (c) 2025, BlackBerry Limited. All rights reserved.
 *
 * BlackBerry Limited and its licensors retain all intellectual property and
 * proprietary rights in and to this software and related documentation. Any
 * use, reproduction, disclosure or distribution of this software and related
 * documentation without an express license agreement from BlackBerry Limited
 * is strictly prohibited.
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char* argv[])
{
	int i, j;

	i = 0;

	if (argc == 1)
	{
		printf("ERROR: Program has to be run with command-line arguments, for example: \n\n");
		printf("hello This is some text\n");
		return EXIT_FAILURE;
	}

	while (1)
	{
		printf("#%d: ", i++);
		for (j = 1; j < argc; j++)
		{
			printf("%s ", argv[j]);
		}
		printf("\n");
		sleep(1);
	}
	return EXIT_SUCCESS;
}

