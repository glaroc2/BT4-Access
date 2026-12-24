/* The PUBLIC half of the key that THIS fork's releases (glaroc2/BT4-Access) are signed with, for the automatic update
 * (gs/net_update.c). update_key.h keeps the official key as it is: gs/online_route.h checks the online service's signed
 * routing with it, so replacing it there would cut this version off from online play.
 * The private half is the repository secret ACCESS_SIGNING_KEY (.github/workflows/accessible-release.yml). */
#ifndef PORT_UPDATE_KEY_ACCESS_H
#define PORT_UPDATE_KEY_ACCESS_H
#ifdef PORT_UPDATE_TEST_KEY /* (testing only, as in update_key.h) */
#define PORT_ACCESS_UPDATE_KEY PORT_UPDATE_TEST_KEY
#else
#define PORT_ACCESS_UPDATE_KEY "b74ea79005721e614c5887f81d4922fec64da0605a3e93149a29c57eb66b86e4"
#endif
#endif
