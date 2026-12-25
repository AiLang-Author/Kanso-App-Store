// Eyes

#include "Eyes.h"
#include "EyesView.h"

#include <Alert.h>
#include <Path.h>
#include <Roster.h>
#include <Deskbar.h>

#include <stdio.h>
#include <string.h>

int main( void)
{
	Eyes* Application = new Eyes();

	delete Application;

	return( 0);
}

Eyes::Eyes( void)
    : BApplication( APPLICATION_SIGNATURE)
{
	auto_ptr< BDeskbar> pDeskbar( new BDeskbar());

	// If already installed--remove
	if( pDeskbar->HasItem( VIEW_SIGNATURE))
	{
		status_t err = pDeskbar->RemoveItem( VIEW_SIGNATURE);

		if( err != B_OK)
		{
			( new BAlert( NULL, strerror( err), "OK"))->Go( 0);
		}
	}
	else
	{
		// The Images folder is installed here, not beside the program.
		const char* ApplicationDirectory = "/usr/share/kanso/DeskbarEyes";

		// ??? MM View BRect an Bitmap angepasst
		auto_ptr< EyesView> pReplicant( new EyesView( ApplicationDirectory, BRect( 0, 0, 30, 15)));

		status_t err = pDeskbar->AddItem( pReplicant.get());

		if( err != B_OK)
		{
			( new BAlert( NULL, strerror( err), "OK"))->Go( 0);
		}
	}
}
