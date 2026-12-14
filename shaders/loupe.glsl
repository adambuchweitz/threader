precision mediump float;
/** @resolution */
uniform vec2 u_resolution;
/** @backdrop */
uniform sampler2D u_bg;
/**
 * @label Zoom
 * @default 2.4
 * @range 1, 5
 */
uniform float u_zoom;
void main(){
 vec2 uv=gl_FragCoord.xy/u_resolution;
 vec2 c=uv-0.5; float r=length(c)*2.0;
 vec2 suv=0.5+c/u_zoom*(1.0+0.12*r*r);
 vec4 col=texture2D(u_bg,suv);
 col.rgb*=1.0-0.22*smoothstep(0.75,1.0,r);
 col.rgb+=smoothstep(0.45,0.0,length(c-vec2(-0.16,0.18)))*0.10;
 gl_FragColor=vec4(col.rgb,1.0)*(1.0-smoothstep(0.98,1.0,r));
}