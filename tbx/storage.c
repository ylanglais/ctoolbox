
/*    
    This code is under GPL. Please read license terms and conditions at http://www.gnu.org/

    Yann LANGLAIS

    Changelog:
    11/03/2002  1.0 make code reentrant w/ pthread_mutexes
	18/07/2016	1.1 free mutex in destroy.
	26/10/2017	1.2 add storage_set
*/   

#include <stdlib.h>
#include <strings.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
#include <fcntl.h>

#ifdef __reentrant__
#include <pthread.h>
#define storage_lock(x)   pthread_mutex_lock((x)->mp)
#define storage_unlock(x) pthread_mutex_unlock((x)->mp)
#else
#define storage_lock(x)
#define storage_unlock(x)
#endif

#include "mem.h"
#include "err.h"

char storage_MODULE[]     = "Simple storage management (dynamic arrays w/o deletion)";
char storage_PURPOSE[]    = "Simple storage management (dynamic arrays w/o deletion)";
char storage_VERSION[]    = "1.3";
char storage_DATEVER[]    = "14/12/2026";

const char storage_sign[] = "-->storage<--";

typedef struct {
	size_t unit;
	size_t grain;
	int    used;
	int    allocated;
	int    pages;
	char **data;
    #ifdef __reentrant__
    pthread_mutex_t  *mp;
    #endif  
	char **fix;
} storage_t, *pstorage_t;

#define __storage_c__
#include "storage.h"
#undef  __storage_c__


pstorage_t storage_destroy(pstorage_t ps) {
	int i;
	if (ps) { 
		storage_lock(ps);
		/* free all pages: */
		for (i = 0; i < ps->pages; i++) 
			if (ps->data[i]) mem_free(ps->data[i]);
		/* free page array: */
		mem_free(ps->data);
		storage_unlock(ps);
		#ifdef __reentrant__
		pthread_mutex_destroy(ps->mp);
		mem_free(ps->mp);
		#endif
		if (ps->fix) ps->fix = mem_free(ps->fix);	
		mem_free(ps);
	}
	return NULL;
}

size_t storage_sizeof() { return sizeof(storage_t); }

pstorage_t storage_new(size_t unit, size_t grain) {
	pstorage_t ps;
	if (!(ps          = (pstorage_t) mem_zmalloc(sizeof(storage_t)))) return NULL;
	if (!(ps->data    = (char **)    mem_zmalloc(sizeof(char *))))    return storage_destroy(ps);
	if (!(ps->data[0] = (char *)     mem_zmalloc(unit * grain)))      return storage_destroy(ps);
	ps->grain = grain;
	ps->unit  = unit;
	ps->used  = 0;
	ps->pages = 1;
	ps->allocated = grain;
	#ifdef __reentrant__
	ps->mp = (pthread_mutex_t *) mem_zmalloc(sizeof(pthread_mutex_t));
	pthread_mutex_init(ps->mp, NULL);
	#endif
	return ps;
}

int storage_morecore(pstorage_t ps) {
	char *p;

	if (!ps) return 1;
	if (ps->used < ps->allocated - 1) return 0;

	/* Need more room! 
	 * Room extension CANNOT be done by resizing since realloc may change storage location.
	 * Thus, in this case,  pointers refering to stored data within the storage area
	 * would point to anywhere but expected data!!!
	 * Instead, room extension can be done by resizing a page array and allocate a 
	 * new page of grain * unit bytes. This way, we are sure that allocated areas will
	 * not be moved.
	 */
	
	/* resize page array: */
	ps->pages++;
	if (!(p = (char *) mem_realloc((char *) ps->data, ps->pages * sizeof(char *)))) {
		storage_unlock(ps);
		return 2;
	}
	ps->data = (char **) p;

	/* allocate a new page at the end of the page array: */
	if (!(ps->data[ps->pages - 1] = (char *) mem_zmalloc(ps->grain * ps->unit))) {
		storage_unlock(ps);
		return 3;
	}
	ps->allocated += ps->grain;
	return 0;
}

char *storage_alloc(pstorage_t ps) {
	char *p;

	if (!ps) return NULL;
	storage_lock(ps);	
	if (storage_morecore(ps)) {
		storage_unlock(ps);
		return NULL;
	}

	/* retrieve page: */
	p = ps->data[ps->used / ps->grain];

	/* retrieve offset with the page: */
	p += (ps->used % ps->grain) * ps->unit; 
	ps->used++;
	storage_unlock(ps);
	return p;
}

char *storage_add(pstorage_t ps, char *pdata) {
	char *p;
	if (!ps) return NULL;
	if (!(p = storage_alloc(ps))) return NULL;
	if (pdata != NULL) memcpy((void *) p, (void *) pdata, ps->unit);
	return p;
}

char * storage_get(pstorage_t ps, int i) {
	if (!ps) return NULL;
	if (i < 0 || i > ps->used) return NULL;
	return ps->data[i / ps->grain] + ((i % ps->grain) * ps->unit);
}

char * storage_set(pstorage_t ps, int i, char *pdata) {
	char *p;
	if (!ps) return NULL;
	if (i < 0 || i > ps->used) return NULL;
	p = ps->data[i / ps->grain] + ((i % ps->grain) * ps->unit);
	memcpy(p, pdata, ps->unit);
	return p;
}

int storage_used(pstorage_t ps) {
	if (ps) return ps->used;
	return -1;
}

int storage_allocated(pstorage_t ps) {
	if (ps) return ps->allocated;
	return -1;
}

int storage_available(pstorage_t ps) {
	if (ps) return ps->allocated - ps->used;
	return -1;
}

int storage_grain(pstorage_t ps) {
	if (ps) return ps->grain;
	return -1;
}

int storage_unit(pstorage_t ps) {
	if (ps) return ps->unit;
	return -1;
}

int storage_pages(pstorage_t ps) {
	if (ps) return ps->pages;
	return -1;
}

int storage_save(pstorage_t p, char *fname) {
	int f;
	if (!p) {
		err_error("no storage to save");
		return 1;
	}
	if ((f = open(fname, O_WRONLY | O_CREAT | O_TRUNC, 0666)) < 0) {
		err_error("cannot open %f to save storage");	
		return 2;
	}
	write(f, storage_sign,    strlen(storage_sign));
	write(f, &(p->unit),      sizeof(size_t));
	write(f, &(p->grain),     sizeof(size_t));
	write(f, &(p->used),      sizeof(int));
	write(f, &(p->allocated), sizeof(int));
	write(f, &(p->pages),     sizeof(int));
	for (int i = 0; i < p->pages; i++) {
		printf("p->data+%d = %x\n", i, p->data+i);
		write(f, p->data+i,   sizeof(char *));
		write(f, p->data[i],  p->unit * p->grain);
	}
	close(f);
	return 0;
}

pstorage_t 
storage_load(char *fname) {
	int f;
	char sign[100];
	pstorage_t s = NULL;

	memset(sign, 0, 100);

	if ((f = open(fname, O_RDONLY)) < 0) {
		err_error("cannot open %f to load storage data");	
		return NULL;
	}

	read(f, sign, strlen(storage_sign));
	if (strncmp(sign, storage_sign, strlen(storage_sign))) {
		err_error("not a storage file");
		close(f);
		return NULL;
	}
	if (!(s = (pstorage_t) mem_zmalloc(sizeof(storage_t)))) {
		err_error("cannot allocate");
		close(f);
		return NULL;
	}

	read(f, &(s->unit),  	 sizeof(size_t));
	read(f, &(s->grain), 	 sizeof(size_t));
	read(f, &(s->used),  	 sizeof(int));
	read(f, &(s->allocated), sizeof(int));
	read(f, &(s->pages),     sizeof(int));

	s->fix  = (char **) mem_zmalloc(s->pages * sizeof(char *));
	s->data = (char **) mem_zmalloc(s->pages * sizeof(char *));
	
	for (int i = 0; i < s->pages; i++) {
		read(f, s->fix+i, sizeof(char *));
		s->data[i] = (char *) mem_zmalloc(s->grain * s->unit);
		read(f, s->data[i], s->grain * s->unit);
	}
	close(f);

	#ifdef __reentrant__
	s->mp = (pthread_mutex_t *) mem_zmalloc(sizeof(pthread_mutex_t));
	#endif
	return s;
}

char *
storage_client_addr_fix(pstorage_t s, char *p) {
	if (!s) return NULL;
	if (!s->fix) return p;

	for (int i = 0; i < s->pages; i++) {
		if (p >= s->fix[i] && p < s->fix[i] + (s->grain * s->unit + 1))
			return s->data[i] + (p - s->fix[i]);
	}
	return p;
}

void
storage_dump(pstorage_t s, void dmp(char *)) {
	if (!s) {
		printf("Null storage, nothing to print\n");
		return;
	}
	printf("storage at %x:\n", s);
	printf("\tunit     : %ul\n", s->unit);
	printf("\tgrain    : %ul\n", s->grain);
	printf("\tused     : %u\n",  s->used);
	printf("\tallocated: %u\n",  s->allocated);
	printf("\tpages    : %u\n",  s->pages);
	printf("\tpage data: %x:\n", s->data);
	for (int i = 0; i < s->pages; i++) {
		printf("\t\tpage[%d] --> %x:\n", i, s->data[i]);
		if (dmp != NULL) {
			for (int j = 0; j < s->grain; j++) {
				//dmp(storage_get(s, i * s->grain + j));
				dmp(s->data[i] + j * s->unit);
			}
		}
	}
	if (!s->fix) {
		printf("\tno fix data\n");
	} else {
		for (int i = 0; i < s->pages; i++)
			printf("\t\tfix[%d] --> %x\n", i, s->fix[i]); 
	}
}

#if defined(_test_storage_)
#include <stdio.h>

struct test {
	char test[5];
	int  value;
};

void __dump(char *tt) {
	struct test *t = (struct test *) tt;
	if (!t || !strlen(t->test)) 
		printf("\t\t --> null data\n");
	else    
		printf("\t\t --> %s: %d\n", t->test, t->value);
}

int main(void) {
	struct test t, *pt;

	pstorage_t ps, p;
	printf("storage test\n");
	ps = storage_new(sizeof(struct test), 5);
	
	int i;	
	for ( i = 0; i < 26; i++) {
		t.test[0] = 'a' + i;
		t.test[1] = 'a' + i;
		t.test[2] = 'a' + i;
		t.test[3] = 	
		t.test[4] = 0;
		t.value   = i;

		storage_add(ps, (char *) &t);
	}
	for (i = 0; i < 26; i++) {
		pt = (struct test *) storage_get(ps, i);
		printf("%d:\t%s -> %d\n", i, pt->test, pt->value);
		//printf("%d:\t%s\n", i, pt->test);
	}
	storage_save(ps, ".test-storage.");
	storage_dump(ps, __dump);
	storage_destroy(ps);
	printf("reload\n");
	p = storage_load(".test-storage.");
	storage_dump(p, __dump);

	for (i = 0; i < 26; i++) {
		pt = (struct test *) storage_get(p, i);
		printf("%d:\t%s -> %d\n", i, pt->test, pt->value);
		//printf("%d:\t%s\n", i, pt->test);
	}
	storage_destroy(p);
	return 0;
}
#endif
