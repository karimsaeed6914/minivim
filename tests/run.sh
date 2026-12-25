for keys in tests/*.keys; do
    name=${keys%.keys}
    cp "$name.start" tests/tmp.txt
    ./minivim tests/tmp.txt < "$keys" > /dev/null
    if cmp -s tests/tmp.txt "$name.expected"; then echo "PASS $name"; else echo "FAIL $name"; fi
done
rm -f tests/tmp.txt
