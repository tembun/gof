#include "human.h"
#include "utils.h"

Human *
create_human(Point *pos)
{
	Human *human = scalloc(1, sizeof(Human));
	human->pos = pos;
	return (human);
}
void
free_human(Human *human)
{
	free(human->pos);
	free(human);
}
