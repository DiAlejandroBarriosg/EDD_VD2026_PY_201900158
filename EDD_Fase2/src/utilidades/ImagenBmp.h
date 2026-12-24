#ifndef IMAGEN_BMP_H
#define IMAGEN_BMP_H

#include <string>
#include "../estructuras/MatrizDispersa.h"

using namespace std;

/**
 * Convierte un lienzo en una imagen BMP (un punto por píxel) para las
 * miniaturas del catálogo. No es un reporte: esos los genera Graphviz.
 */
namespace ImagenBmp {

/** Contenido del archivo .bmp. Los lienzos muy grandes se reducen a 600 por lado. */
string desdeLienzo(const MatrizDispersa& lienzo);

} // namespace ImagenBmp

#endif
