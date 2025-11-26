#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

void*  client( void*  arg )
{
   printf( "This is thread %d\n", pthread_self() );
   return( 0 );
}

int main( void )
{
   pthread_attr_t attr;

   pthread_attr_init( &attr );
   pthread_attr_setdetachstate(
      &attr, PTHREAD_CREATE_DETACHED );
   pthread_create( NULL, &attr, &client, NULL );

   sleep( 1 );
   return EXIT_SUCCESS;
}
