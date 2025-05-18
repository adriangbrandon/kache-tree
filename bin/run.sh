
for b in 128 256 512 1024 2048 4096 8192 16384 32768 65536 131072 262144 524288
do
  ./dfs-kdtree/build/build-k2tree pairs kache 10 $b
  ./dfs-kdtree/build/exp-mult-k2tree kache-$b/uniform.100000 2>> result-$b.txt
  ./dfs-kdtree/build/exp-mult-k2tree kache-$b/uniform.10000 2>> result-$b.txt
  ./dfs-kdtree/build/exp-mult-k2tree kache-$b/uniform.1000 2>> result-$b.txt
  ./dfs-kdtree/build/exp-mult-k2tree kache-$b/uniform.100 2>> result-$b.txt
done

./dfs-kdtree/build/exp-mult-k2tree kache-128/uniform.100000 2>> result-128.txt