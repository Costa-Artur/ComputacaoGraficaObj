
#include <iostream>
#include <fstream>
#include <vector>
#include <GL/freeglut.h>
#include <string>
using namespace std;

//globals

unsigned int elefante;
vector<vector<float>> vertices;
vector<vector<float>> normals;        // Vertex normals (vn)
vector<vector<float>> texCoords;      // Texture coordinates (vt)
vector<vector<int>> faces;
vector<vector<int>> normalIndices;    // Normal indices for faces
vector<vector<int>> texIndices;       // Texture coordinate indices for faces
float rot_ele;

// Transformation variables
float translateX = 0.0f, translateY = -40.0f, translateZ = -105.0f;
float rotateX = 0.0f, rotateY = 0.0f, rotateZ = 0.0f;
float scaleX = 0.4f, scaleY = 0.4f, scaleZ = 0.4f;
bool autoRotate = true;
bool wireframeMode = false;
bool showControls = true;


void loadObj(string fname)
{
    ifstream arquivo(fname);
    if (!arquivo.is_open()) {
        cout << "Arquivo nao encontrado: " << fname << endl;
        exit(1);
    }
    
    // Clear existing data
    vertices.clear();
    normals.clear();
    texCoords.clear();
    faces.clear();
    normalIndices.clear();
    texIndices.clear();
    
    string tipo;
    int vertexCount = 0, normalCount = 0, texCoordCount = 0, faceCount = 0;
    
    cout << "Carregando arquivo OBJ: " << fname << endl;
    
    while (arquivo >> tipo) {
        if (tipo == "v") {
            // Vertex coordinates (v x y z)
            vector<float> vertice;
            float x, y, z;
            arquivo >> x >> y >> z;
            vertice.push_back(x);
            vertice.push_back(y);
            vertice.push_back(z);
            vertices.push_back(vertice);
            vertexCount++;
        }
        else if (tipo == "vn") {
            // Vertex normals (vn x y z)
            vector<float> normal;
            float x, y, z;
            arquivo >> x >> y >> z;
            normal.push_back(x);
            normal.push_back(y);
            normal.push_back(z);
            normals.push_back(normal);
            normalCount++;
        }
        else if (tipo == "vt") {
            // Texture coordinates (vt u v [w])
            vector<float> texCoord;
            float u, v;
            arquivo >> u >> v;
            texCoord.push_back(u);
            texCoord.push_back(v);
            // Optional w coordinate
            if (arquivo.peek() != '\n' && arquivo.peek() != ' ') {
                float w;
                arquivo >> w;
                texCoord.push_back(w);
            }
            texCoords.push_back(texCoord);
            texCoordCount++;
        }
        else if (tipo == "f") {
            // Face definition (f v1/vt1/vn1 v2/vt2/vn2 v3/vt3/vn3)
            vector<int> face, texFace, normalFace;
            string vertex1, vertex2, vertex3;
            arquivo >> vertex1 >> vertex2 >> vertex3;
            
            // Parse each vertex specification
            string vertices_str[3] = {vertex1, vertex2, vertex3};
            
            for (int i = 0; i < 3; i++) {
                string vertexSpec = vertices_str[i];
                
                // Find positions of '/' separators
                size_t firstSlash = vertexSpec.find('/');
                size_t secondSlash = vertexSpec.find('/', firstSlash + 1);
                
                // Extract vertex index (always present)
                int vertexIndex = stoi(vertexSpec.substr(0, firstSlash)) - 1;
                face.push_back(vertexIndex);
                
                // Extract texture coordinate index (if present)
                if (firstSlash != string::npos && secondSlash != string::npos) {
                    if (firstSlash + 1 < secondSlash) {
                        // Format: v/vt/vn
                        int texIndex = stoi(vertexSpec.substr(firstSlash + 1, secondSlash - firstSlash - 1)) - 1;
                        texFace.push_back(texIndex);
                    } else {
                        // Format: v//vn (no texture coordinate)
                        texFace.push_back(-1);
                    }
                    
                    // Extract normal index
                    int normalIndex = stoi(vertexSpec.substr(secondSlash + 1)) - 1;
                    normalFace.push_back(normalIndex);
                } else if (firstSlash != string::npos) {
                    // Format: v/vt (only texture coordinate, no normal)
                    int texIndex = stoi(vertexSpec.substr(firstSlash + 1)) - 1;
                    texFace.push_back(texIndex);
                    normalFace.push_back(-1);
                } else {
                    // Format: v (only vertex index)
                    texFace.push_back(-1);
                    normalFace.push_back(-1);
                }
            }
            
            faces.push_back(face);
            texIndices.push_back(texFace);
            normalIndices.push_back(normalFace);
            faceCount++;
        }
        // Skip other OBJ elements (materials, groups, etc.)
    }
    
    arquivo.close();
    
    // Print loading statistics
    cout << "Dados carregados:" << endl;
    cout << "  Vertices: " << vertexCount << endl;
    cout << "  Normais: " << normalCount << endl;
    cout << "  Coordenadas de textura: " << texCoordCount << endl;
    cout << "  Faces: " << faceCount << endl;
    cout << endl;

    
    // Create display list
    elefante = glGenLists(1);
    glPointSize(2.0);
    glNewList(elefante, GL_COMPILE);
    {
        glPushMatrix();
        
        // Choose rendering mode based on available data
        if (normals.size() > 0) {
            // Render with triangles and normals for proper lighting
            glBegin(GL_TRIANGLES);
            for (int i = 0; i < faces.size(); i++) {
                vector<int> face = faces[i];
                vector<int> normalFace = normalIndices[i];
                vector<int> texFace = texIndices[i];
                
                for (int j = 0; j < 3; j++) {
                    // Set normal if available
                    if (normalFace[j] >= 0 && normalFace[j] < normals.size()) {
                        glNormal3f(normals[normalFace[j]][0], 
                                 normals[normalFace[j]][1], 
                                 normals[normalFace[j]][2]);
                    }
                    
                    // Set texture coordinate if available
                    if (texFace[j] >= 0 && texFace[j] < texCoords.size()) {
                        if (texCoords[texFace[j]].size() >= 2) {
                            glTexCoord2f(texCoords[texFace[j]][0], 
                                       texCoords[texFace[j]][1]);
                        }
                    }
                    
                    // Set vertex
                    if (face[j] >= 0 && face[j] < vertices.size()) {
                        glVertex3f(vertices[face[j]][0], 
                                 vertices[face[j]][1], 
                                 vertices[face[j]][2]);
                    }
                }
            }
            glEnd();
        } else {
            // Fallback to wireframe rendering
            glBegin(GL_LINES);
            for (int i = 0; i < faces.size(); i++) {
                vector<int> face = faces[i];
                
                // Draw triangle edges
                glVertex3f(vertices[face[0]][0], vertices[face[0]][1], vertices[face[0]][2]);
                glVertex3f(vertices[face[1]][0], vertices[face[1]][1], vertices[face[1]][2]);
                
                glVertex3f(vertices[face[1]][0], vertices[face[1]][1], vertices[face[1]][2]);
                glVertex3f(vertices[face[2]][0], vertices[face[2]][1], vertices[face[2]][2]);
                
                glVertex3f(vertices[face[2]][0], vertices[face[2]][1], vertices[face[2]][2]);
                glVertex3f(vertices[face[0]][0], vertices[face[0]][1], vertices[face[0]][2]);
            }
            glEnd();
        }
        
        glPopMatrix();
    }
    glEndList();
}


void reshape(int w, int h)
{
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60, (GLfloat)w / (GLfloat)h, 0.1, 1000.0);

    glMatrixMode(GL_MODELVIEW);
}

void renderText(float x, float y, const char* text) {
    glRasterPos2f(x, y);
    for (const char* c = text; *c != '\0'; c++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
    }
}

void drawControlsOnScreen() {
    if (!showControls) return;
    
    // Save current matrices
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 800, 0, 450);
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    // Disable lighting for text rendering
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    
    // Set text color to white
    glColor3f(1.0f, 1.0f, 1.0f);
    
    // Draw semi-transparent background
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.0f, 0.0f, 0.0f, 0.7f);
    glBegin(GL_QUADS);
        glVertex2f(10, 380);
        glVertex2f(350, 380);
        glVertex2f(350, 440);
        glVertex2f(10, 440);
    glEnd();
    glDisable(GL_BLEND);
    
    // Set text color back to white
    glColor3f(1.0f, 1.0f, 1.0f);
    
    // Draw control instructions
    float startY = 425;
    float lineHeight = 15;
    
    renderText(15, startY, "=== CONTROLES (H para ocultar) ===");
    renderText(15, startY - lineHeight, "WASDQE: Translacao | IJKLUO: Rotacao");
    renderText(15, startY - 2*lineHeight, "+-: Escala | 1-6: Escala por eixo");
    renderText(15, startY - 3*lineHeight, "R: Reset | T: Auto-rot | F: Wireframe");
    
    // Restore matrices
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    
    // Re-enable depth test
    glEnable(GL_DEPTH_TEST);
    if (normals.size() > 0) {
        glEnable(GL_LIGHTING);
    }
}
void drawElephant()
{
    glPushMatrix();
    
    // Set polygon mode based on wireframe toggle
    if (wireframeMode) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    } else {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    
    // Apply transformations
    glTranslatef(translateX, translateY, translateZ);
    glRotatef(rotateX, 1, 0, 0);
    glRotatef(rotateY, 0, 1, 0);
    glRotatef(rotateZ, 0, 0, 1);
    glScalef(scaleX, scaleY, scaleZ);
    
    // Auto rotation (can be toggled)
    if (autoRotate) {
        glRotatef(rot_ele, 0, 1, 0);
    }
    
    glColor3f(1.0, 0.23, 0.27);
    glCallList(elefante);
    glPopMatrix();
    
    if (autoRotate) {
        rot_ele = rot_ele + 0.6;
        if (rot_ele > 360) rot_ele = rot_ele - 360;
    }
}
void display(void)
{
    glClearColor(0.0, 0.0, 0.0, 1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    
    drawElephant();
    drawControlsOnScreen();
    
    glutSwapBuffers();
}

void timer(int value) {
    glutPostRedisplay();
    glutTimerFunc(10, timer, 0);
}

void keyboard(unsigned char key, int x, int y) {
    const float step = 2.0f;
    const float scaleStep = 0.1f;
    const float rotStep = 5.0f;
    
    switch (key) {
        // Translation controls
        case 'w': case 'W': translateY += step; break;      // Move up
        case 's': case 'S': translateY -= step; break;      // Move down
        case 'a': case 'A': translateX -= step; break;      // Move left
        case 'd': case 'D': translateX += step; break;      // Move right
        case 'q': case 'Q': translateZ += step; break;      // Move forward
        case 'e': case 'E': translateZ -= step; break;      // Move backward
        
        // Rotation controls
        case 'i': case 'I': rotateX += rotStep; break;      // Rotate around X+
        case 'k': case 'K': rotateX -= rotStep; break;      // Rotate around X-
        case 'j': case 'J': rotateY += rotStep; break;      // Rotate around Y+
        case 'l': case 'L': rotateY -= rotStep; break;      // Rotate around Y-
        case 'u': case 'U': rotateZ += rotStep; break;      // Rotate around Z+
        case 'o': case 'O': rotateZ -= rotStep; break;      // Rotate around Z-
        
        // Scale controls
        case '+': case '=': 
            scaleX += scaleStep; 
            scaleY += scaleStep; 
            scaleZ += scaleStep; 
            break;                                           // Scale up
        case '-': case '_': 
            if (scaleX > scaleStep && scaleY > scaleStep && scaleZ > scaleStep) {
                scaleX -= scaleStep; 
                scaleY -= scaleStep; 
                scaleZ -= scaleStep;
            }
            break;                                           // Scale down
        
        // Individual axis scaling
        case '1': scaleX += scaleStep; break;               // Scale X+
        case '2': if (scaleX > scaleStep) scaleX -= scaleStep; break; // Scale X-
        case '3': scaleY += scaleStep; break;               // Scale Y+
        case '4': if (scaleY > scaleStep) scaleY -= scaleStep; break; // Scale Y-
        case '5': scaleZ += scaleStep; break;               // Scale Z+
        case '6': if (scaleZ > scaleStep) scaleZ -= scaleStep; break; // Scale Z-
        
        // Reset transformations
        case 'r': case 'R':
            translateX = 0.0f; translateY = -40.0f; translateZ = -105.0f;
            rotateX = rotateY = rotateZ = 0.0f;
            scaleX = scaleY = scaleZ = 0.4f;
            break;
        
        // Toggle auto rotation
        case 't': case 'T':
            autoRotate = !autoRotate;
            break;
        
        // Toggle wireframe mode
        case 'f': case 'F':
            wireframeMode = !wireframeMode;
            cout << "Modo wireframe: " << (wireframeMode ? "ON" : "OFF") << endl;
            break;
        
        // Toggle on-screen controls display
        case 'h': case 'H':
            showControls = !showControls;
            break;
        
        // Exit
        case 27: // ESC key
            exit(0);
            break;
    }
    
    glutPostRedisplay();
}

void printControls() {
    cout << "\n=== CONTROLES DO OBJETO ===\n";
    cout << "TRANSLACAO:\n";
    cout << "  W/S - Mover para cima/baixo\n";
    cout << "  A/D - Mover para esquerda/direita\n";
    cout << "  Q/E - Mover para frente/tras\n\n";
    cout << "ROTACAO:\n";
    cout << "  I/K - Rotacao em X\n";
    cout << "  J/L - Rotacao em Y\n";
    cout << "  U/O - Rotacao em Z\n\n";
    cout << "ESCALA:\n";
    cout << "  +/- - Escalar uniformemente\n";
    cout << "  1/2 - Escalar eixo X\n";
    cout << "  3/4 - Escalar eixo Y\n";
    cout << "  5/6 - Escalar eixo Z\n\n";
    cout << "OUTROS:\n";
    cout << "  R - Reset transformacoes\n";
    cout << "  T - Ligar/desligar rotacao automatica\n";
    cout << "  F - Alternar modo wireframe/solido\n";
    cout << "  H - Mostrar/ocultar controles na tela\n";
    cout << "  ESC - Sair\n";
    cout << "============================\n";
    cout << "NOTA: Controles tambem sao exibidos na tela!\n";
    cout << "Use 'H' para mostrar/ocultar os controles na tela.\n\n";
}

void setupLighting() {
    // Enable lighting if normals are available
    if (normals.size() > 0) {
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        
        // Light position
        GLfloat lightPos[] = { 1.0f, 1.0f, 1.0f, 0.0f };
        glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
        
        // Light properties
        GLfloat lightAmbient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
        GLfloat lightDiffuse[] = { 0.8f, 0.8f, 0.8f, 1.0f };
        GLfloat lightSpecular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        
        glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
        glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);
        
        // Material properties
        GLfloat materialAmbient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
        GLfloat materialDiffuse[] = { 1.0f, 0.23f, 0.27f, 1.0f };
        GLfloat materialSpecular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat materialShininess = 50.0f;
        
        glMaterialfv(GL_FRONT, GL_AMBIENT, materialAmbient);
        glMaterialfv(GL_FRONT, GL_DIFFUSE, materialDiffuse);
        glMaterialfv(GL_FRONT, GL_SPECULAR, materialSpecular);
        glMaterialf(GL_FRONT, GL_SHININESS, materialShininess);
        
        // Enable color material
        glEnable(GL_COLOR_MATERIAL);
        glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
        
        cout << "Lighting habilitado (normais encontradas)" << endl;
    } else {
        cout << "Lighting desabilitado (sem normais)" << endl;
    }
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 450);
    glutInitWindowPosition(20, 20);
    glutCreateWindow("Carregar OBJ - Vertices, Normais e Texturas");
    
    // Enable depth testing
    glEnable(GL_DEPTH_TEST);
    
    // Load OBJ file
    loadObj("data/mba1.obj");
    
    // Setup lighting based on loaded data
    setupLighting();
    
    // Register callback functions
    glutReshapeFunc(reshape);
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(10, timer, 0);
    
    // Print controls to console
    printControls();
    
    glutMainLoop();
    return 0;
}