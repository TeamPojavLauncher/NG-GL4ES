#include <dlfcn.h>
#include <string.h>

#include "gl4es.h"
#include "attributes.h"

#define STUB errorShim(GL_INVALID_VALUE);

NonAliasExportDecl(void,glClampColorARB,(GLenum target, GLenum clamp)){STUB}


NonAliasExportDecl(void, glBeginConditionalRender, (GLuint id, GLenum mode)) { noerrorShim(); }
NonAliasExportDecl(void, glEndConditionalRender, (void)) { noerrorShim(); }

NonAliasExportDecl(void, glPrimitiveRestartIndex, (GLuint index)) { noerrorShim(); }

NonAliasExportDecl(void, glProvokingVertex, (GLenum mode)) { noerrorShim(); }

void APIENTRY_GL4ES gl4es_glGetActiveUniform(GLuint program, GLuint index, GLsizei bufSize, GLsizei* length,
                                             GLint* size, GLenum* type, GLchar* name);
NonAliasExportDecl(void, glGetActiveUniformName,
                   (GLuint program, GLuint uniformIndex, GLsizei bufSize, GLsizei* length, GLchar* uniformName)) {
    GLint size = 0;
    GLenum type = 0;
    gl4es_glGetActiveUniform(program, uniformIndex, bufSize, length, &size, &type, uniformName);
}

typedef void (*ng_TexStorage2DMS_t)(GLenum, GLsizei, GLenum, GLsizei, GLsizei, GLboolean);
typedef void (*ng_TexStorage3DMS_t)(GLenum, GLsizei, GLenum, GLsizei, GLsizei, GLsizei, GLboolean);

NonAliasExportDecl(void, glTexImage2DMultisample,
                   (GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height,
                    GLboolean fixedsamplelocations)) {
    static ng_TexStorage2DMS_t fn = NULL;
    if (!fn) fn = (ng_TexStorage2DMS_t)dlsym(RTLD_DEFAULT, "glTexStorage2DMultisample");
    if (!fn) {
        errorShim(GL_INVALID_OPERATION);
        return;
    }
    fn(target, samples, internalformat, width, height, fixedsamplelocations);
}

NonAliasExportDecl(void, glTexImage3DMultisample,
                   (GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height,
                    GLsizei depth, GLboolean fixedsamplelocations)) {
    static ng_TexStorage3DMS_t fn = NULL;
    if (!fn) fn = (ng_TexStorage3DMS_t)dlsym(RTLD_DEFAULT, "glTexStorage3DMultisample");
    if (!fn) {
        errorShim(GL_INVALID_OPERATION);
        return;
    }
    fn(target, samples, internalformat, width, height, depth, fixedsamplelocations);
}

#ifndef GL_INT_2_10_10_10_REV
#define GL_INT_2_10_10_10_REV 0x8D9F
#endif

static int ng_unpack_2_10_10_10(GLenum type, GLuint v, GLboolean normalized, GLfloat* out) {
    if (type == GL_UNSIGNED_INT_2_10_10_10_REV) {
        out[0] = (GLfloat)(v & 0x3FF);
        out[1] = (GLfloat)((v >> 10) & 0x3FF);
        out[2] = (GLfloat)((v >> 20) & 0x3FF);
        out[3] = (GLfloat)((v >> 30) & 0x3);
        if (normalized) {
            out[0] /= 1023.0f;
            out[1] /= 1023.0f;
            out[2] /= 1023.0f;
            out[3] /= 3.0f;
        }
        return 1;
    }
    if (type == GL_INT_2_10_10_10_REV) {
        GLint x = (GLint)(v & 0x3FF);
        GLint y = (GLint)((v >> 10) & 0x3FF);
        GLint z = (GLint)((v >> 20) & 0x3FF);
        GLint w = (GLint)((v >> 30) & 0x3);
        if (x & 0x200) x -= 0x400;
        if (y & 0x200) y -= 0x400;
        if (z & 0x200) z -= 0x400;
        if (w & 0x2) w -= 0x4;
        out[0] = (GLfloat)x;
        out[1] = (GLfloat)y;
        out[2] = (GLfloat)z;
        out[3] = (GLfloat)w;
        if (normalized) {
            for (int i = 0; i < 3; i++) {
                out[i] /= 511.0f;
                if (out[i] < -1.0f) out[i] = -1.0f;
            }
            out[3] /= 1.0f;
            if (out[3] < -1.0f) out[3] = -1.0f;
        }
        return 1;
    }
    return 0;
}

#define NG_PACKED_TEXCOORD(N)                                                                                      \
    NonAliasExportDecl(void, glTexCoordP##N##ui, (GLenum type, GLuint coords)) {                                   \
        GLfloat c[4];                                                                                              \
        if (!ng_unpack_2_10_10_10(type, coords, GL_FALSE, c)) {                                                    \
            errorShim(GL_INVALID_ENUM);                                                                            \
            return;                                                                                                \
        }                                                                                                          \
        gl4es_glTexCoord4f(c[0], N > 1 ? c[1] : 0.0f, N > 2 ? c[2] : 0.0f, N > 3 ? c[3] : 1.0f);                    \
    }                                                                                                              \
    NonAliasExportDecl(void, glTexCoordP##N##uiv, (GLenum type, const GLuint* coords)) {                           \
        glTexCoordP##N##ui(type, coords[0]);                                                                       \
    }                                                                                                              \
    NonAliasExportDecl(void, glMultiTexCoordP##N##ui, (GLenum texture, GLenum type, GLuint coords)) {              \
        GLfloat c[4];                                                                                              \
        if (!ng_unpack_2_10_10_10(type, coords, GL_FALSE, c)) {                                                    \
            errorShim(GL_INVALID_ENUM);                                                                            \
            return;                                                                                                \
        }                                                                                                          \
        gl4es_glMultiTexCoord4f(texture, c[0], N > 1 ? c[1] : 0.0f, N > 2 ? c[2] : 0.0f, N > 3 ? c[3] : 1.0f);      \
    }                                                                                                              \
    NonAliasExportDecl(void, glMultiTexCoordP##N##uiv, (GLenum texture, GLenum type, const GLuint* coords)) {      \
        glMultiTexCoordP##N##ui(texture, type, coords[0]);                                                         \
    }
NG_PACKED_TEXCOORD(1)
NG_PACKED_TEXCOORD(2)
NG_PACKED_TEXCOORD(3)
NG_PACKED_TEXCOORD(4)
#undef NG_PACKED_TEXCOORD

NonAliasExportDecl(void, glNormalP3ui, (GLenum type, GLuint coords)) {
    GLfloat c[4];
    if (!ng_unpack_2_10_10_10(type, coords, GL_TRUE, c)) {
        errorShim(GL_INVALID_ENUM);
        return;
    }
    gl4es_glNormal3f(c[0], c[1], c[2]);
}
NonAliasExportDecl(void, glNormalP3uiv, (GLenum type, const GLuint* coords)) { glNormalP3ui(type, coords[0]); }

NonAliasExportDecl(void, glColorP3ui, (GLenum type, GLuint color)) {
    GLfloat c[4];
    if (!ng_unpack_2_10_10_10(type, color, GL_TRUE, c)) {
        errorShim(GL_INVALID_ENUM);
        return;
    }
    gl4es_glColor4f(c[0], c[1], c[2], 1.0f);
}
NonAliasExportDecl(void, glColorP3uiv, (GLenum type, const GLuint* color)) { glColorP3ui(type, color[0]); }

NonAliasExportDecl(void, glColorP4ui, (GLenum type, GLuint color)) {
    GLfloat c[4];
    if (!ng_unpack_2_10_10_10(type, color, GL_TRUE, c)) {
        errorShim(GL_INVALID_ENUM);
        return;
    }
    gl4es_glColor4f(c[0], c[1], c[2], c[3]);
}
NonAliasExportDecl(void, glColorP4uiv, (GLenum type, const GLuint* color)) { glColorP4ui(type, color[0]); }

NonAliasExportDecl(void, glSecondaryColorP3ui, (GLenum type, GLuint color)) {
    GLfloat c[4];
    if (!ng_unpack_2_10_10_10(type, color, GL_TRUE, c)) {
        errorShim(GL_INVALID_ENUM);
        return;
    }
    gl4es_glSecondaryColor3f(c[0], c[1], c[2]);
}
NonAliasExportDecl(void, glSecondaryColorP3uiv, (GLenum type, const GLuint* color)) {
    glSecondaryColorP3ui(type, color[0]);
}
