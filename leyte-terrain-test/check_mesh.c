#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

typedef HRESULT (WINAPI *CreateFileParser)(void **);
typedef HRESULT (WINAPI *RegisterTemplates)(void *, const void *, DWORD);
typedef HRESULT (WINAPI *CreateEnumerator)(void *, const void *, DWORD, void **);
typedef HRESULT (WINAPI *NextData)(void *, void **);
typedef HRESULT (WINAPI *ReadData)(void *, const char *, DWORD *, void **);
typedef HRESULT (WINAPI *ReadType)(void *, const GUID **);
typedef ULONG (WINAPI *Release)(void *);
#define METHOD(obj, index, type) ((type)(*(void ***)(obj))[index])
#define CHECK(call) do { HRESULT result = (call); if (FAILED(result)) { \
    fprintf(stderr, "%s failed: %08lx\n", #call, (unsigned long)result); return 1; \
} } while (0)

int main(int argc, char **argv)
{
    HMODULE library;
    FILE *image;
    void *parser, *enumerator, *mesh, *child, *bytes;
    const GUID *type;
    unsigned char templates[0xCCE];
    DWORD size, vertices, faces;
    int arg, children;
    if (argc < 3) {
        fprintf(stderr, "Usage: check_mesh game.exe mesh.x [mesh.x ...]\n");
        return 1;
    }
    SetErrorMode(SEM_NOGPFAULTERRORBOX);
    image = fopen(argv[1], "rb");
    if (!image || fseek(image, 0x25A268, SEEK_SET)
        || fread(templates, sizeof templates, 1, image) != 1
        || memcmp(templates, "xof 0302bin 0064", 16))
        return 1;
    fclose(image);

    library = LoadLibraryA("d3dxof.dll");
    if (!library)
        return 1;
    CHECK(((CreateFileParser)GetProcAddress(library, "DirectXFileCreate"))(&parser));
    CHECK(METHOD(parser, 5, RegisterTemplates)(parser, templates, sizeof templates));
    for (arg = 2; arg < argc; arg++) {
        CHECK(METHOD(parser, 3, CreateEnumerator)(parser, argv[arg], 0, &enumerator));
        CHECK(METHOD(enumerator, 3, NextData)(enumerator, &mesh));
        CHECK(METHOD(mesh, 6, ReadType)(mesh, &type));
        if (type->Data1 != 0x3D82AB44) {
            fprintf(stderr, "First object is not a Mesh: %08lx\n", (unsigned long)type->Data1);
            return 1;
        }
        CHECK(METHOD(mesh, 5, ReadData)(mesh, NULL, &size, &bytes));
        if (size < 2 * sizeof(DWORD)) return 1;
        vertices = ((DWORD *)bytes)[0];
        if (vertices > (size - 2 * sizeof(DWORD)) / (3 * sizeof(float))) return 1;
        faces = ((DWORD *)bytes)[1 + 3 * vertices];
        printf("%s: %lu vertices, %lu faces", argv[arg], (unsigned long)vertices,
               (unsigned long)faces);
        for (children = 0; children < 2; children++) {
            CHECK(METHOD(mesh, 7, NextData)(mesh, &child));
            METHOD(child, 2, Release)(child);
        }
        puts(", two child objects parsed");
        METHOD(mesh, 2, Release)(mesh);
        METHOD(enumerator, 2, Release)(enumerator);
    }
    METHOD(parser, 2, Release)(parser);
    return 0;
}






