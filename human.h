#ifndef HUMAN_H_
#define HUMAN_H_
#include "utils.h"

typedef struct {
	Point *pos;
} Human;

Human *create_human(Point *pos);
void free_human(Human *human);
#endif /* HUMAN_H_ */
