CC =			cc
PKGS =			sdl2 SDL2_ttf
CFLAGS =		-Wall -Wextra -Wpedantic `pkg-config --cflags ${PKGS}`
CFLAGS_RELEASE =	${CFLAGS} -O2 -DNDEBUG
CFLAGS_DEBUG =		${CFLAGS} -g
CFLAGS_DEV =		${CFLAGS}
CFLAGS_PREPROC =	${CFLAGS} -E
INCS =			-I/usr/local/include
LIBS =			-L/usr/local/lib `pkg-config --libs ${PKGS}` -lm
PREFIX =		/usr/local
BINDIR =		bin
BIN_MODE =		0755
STRIP =		strip
SRC =			gof.c game.c seed.c human.c tick.c tick_human.c sdl.c utils.c
HEADERS =		game.h seed.h human.h tick.h tick_human.h sdl.h utils.h types.h config.h
SRC_ALL =		${SRC} ${HEADERS}
BIN =			gof

all: dev

dev: ${SRC_ALL}
	${CC} ${CFLAGS_DEV} -o ${BIN} ${INCS} ${LIBS} ${SRC}

debug: ${SRC_ALL}
	${CC} ${CFLAGS_DEBUG} -o ${BIN} ${INCS} ${LIBS} ${SRC}

preproc: ${SRC_ALL}
	${CC} ${CFLAGS_PREPROC} ${INCS} ${SRC}

release: ${SRC_ALL}
	${CC} ${CFLAGS_RELEASE} -o ${BIN} ${INCS} ${LIBS} ${SRC}

install: release
	mkdir -p ${PREFIX}/${BINDIR}
	cp ${BIN} ${PREFIX}/${BINDIR}
	@chmod ${BIN_MODE} ${PREFIX}/${BINDIR}/${BIN}
	${STRIP} ${PREFIX}/${BINDIR}/${BIN}

.PHONY: clean
clean:
	rm -f ${BIN}
