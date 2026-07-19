cd "$(dirname "$0")" 
echo "Compiling shaders"
./compile_shader.sh fullscreen
./compile_shader.sh bezier
./compile_shader.sh circle
