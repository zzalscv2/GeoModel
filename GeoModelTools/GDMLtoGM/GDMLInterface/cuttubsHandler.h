
#ifndef cuttubsHandler_H
#define cuttubsHandler_H

#include "GDMLInterface/GDMLHandler.h"
#include "GDMLInterface/GDMLController.h"
#include <string>

class cuttubsHandler:public GDMLHandler {
public:
  cuttubsHandler(std::string, GDMLController*);
	void ElementHandle();

};


#endif /* end of include guard:  */
