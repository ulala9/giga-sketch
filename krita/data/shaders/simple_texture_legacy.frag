/*
 *  shader for handling scaling
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

uniform sampler2D texture0;

varying mediump vec4 v_textureCoordinate;

void main() {
    vec4 col = texture2D(texture0, v_textureCoordinate.st);


#ifdef USE_OCIO
    gl_FragColor = OCIODisplay(col);
#else /* USE_OCIO */
    gl_FragColor = col;
#endif /* USE_OCIO */

#ifdef GIGA_GRAYSCALE
    // Giga Sketch: grayscale view (see highq_downscale.frag)
    {
        vec3 giga_lin = pow(max(gl_FragColor.rgb, vec3(0.0)), vec3(2.2));
        float giga_y = dot(giga_lin, vec3(0.2126, 0.7152, 0.0722));
        gl_FragColor.rgb = vec3(pow(giga_y, 1.0 / 2.2));
    }
#endif /* GIGA_GRAYSCALE */
}
