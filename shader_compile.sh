shopt -s nullglob
mkdir -p shader/spir-v

for f in shader/*.{vert,frag}; do
    name=${f##*/}                             
    glslc "$f" -o "shader/spir-v/${name/./_}.spv" 
done
