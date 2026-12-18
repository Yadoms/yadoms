#include "stdafx.h"
#include "Type.h"

namespace notification::change
{

   DECLARE_ENUM_IMPLEMENTATION(EChangeType,
                               ((Create))
                               ((Update))
                               ((Delete))
                               ((Blacklist))
   )     
   
}
