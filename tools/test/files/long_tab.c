/*
	the quick brown fox jumped over the lazy dog.	The quick brown fox jumped over the lazy dog.	The quick brown fox jumped over the lazy dog.	The quick brown fox jumped over the lazy dog.	The quick brown fox jumped over the lazy dog.
*/
int main(int argc, char argv[])
{
   int ret = argc;
	int i;
	for(i = 0; i < argc; ++i)
		printf("argv[%d] = %s\n", i, argv[i]);
	return ret;
}
