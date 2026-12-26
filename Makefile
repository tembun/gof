CC =			cc
CFLAGS_CHECK =		-Wall -Wextra -Wpedantic
PKGS =			sdl2 SDL2_ttf
CFLAGS =		`pkg-config --cflags ${PKGS}`
CFLAGS_RELEASE =	${CFLAGS_CHECK} -O2 -DNDEBUG
CFLAGS_DBG =
CFLAGS_DEBUG =		-g ${CFLAGS_DBG}
CFLAGS_DEV =		${CFLAGS_CHECK} ${CFLAGS_DBG}
CFLAGS_PREPROC =	-E
INCS =			-I/usr/local/include
LIBS =			-L/usr/local/lib -lm `pkg-config --libs ${PKGS}`
PREFIX =		/usr/local
BINDIR =		bin
BIN_MODE =		0755
STRIP =		strip
SRC =			gof.c game.c seed.c human.c sdl.c utils.c
HEADERS =		game.h seed.h human.h sdl.h utils.h
SRC_ALL =		${SRC} ${HEADERS}
BIN =			gof

all: dev

dev: ${SRC_ALL}
	${CC} ${CFLAGS} ${CFLAGS_DEV} -o ${BIN} ${INCS} ${LIBS} ${SRC}

debug: ${SRC_ALL}
	${CC} ${CFLAGS} ${CFLAGS_DEBUG} -o ${BIN} ${INCS} ${LIBS} ${SRC}

preproc: ${SRC_ALL}
	${CC} ${CFLAGS} ${CFLAGS_DEV} ${CFLAGS_PREPROC} ${INCS} ${SRC}

release: ${SRC_ALL}
	${CC} ${CFLAGS} ${CFLAGS_RELEASE} -o ${BIN} ${INCS} ${LIBS} ${SRC}

install: release
	mkdir -p ${PREFIX}/${BINDIR}
	cp ${BIN} ${PREFIX}/${BINDIR}
	@chmod ${BIN_MODE} ${PREFIX}/${BINDIR}/${BIN}
	${STRIP} ${PREFIX}/${BINDIR}/${BIN}

.PHONY: clean
clean:
	rm -f ${BIN}
