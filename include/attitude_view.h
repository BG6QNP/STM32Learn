#ifndef ATTITUDE_VIEW_H
#define ATTITUDE_VIEW_H

#include "attitude_filter.h"

void AttitudeView_ShowError(void);
void AttitudeView_Draw(const Attitude_t *att);

#endif /* ATTITUDE_VIEW_H */
