import sys
import struct
import subprocess

def main():
    if len(sys.argv) != 3:
        print("Usage: python3 extract_bin.py <input_macho> <output_bin>")
        sys.exit(1)

    input_path = sys.argv[1]
    output_path = sys.argv[2]

    # Use otool to find the offset and size of __text section
    # otool -l <file>
    try:
        result = subprocess.run(['otool', '-l', input_path], capture_output=True, text=True, check=True)
    except subprocess.CalledProcessError as e:
        print(f"Error running otool: {e}")
        sys.exit(1)

    lines = result.stdout.split('\n')
    offset = 0
    size = 0
    found_text_section = False

    for i, line in enumerate(lines):
        if 'sectname __text' in line:
            # Check if it's in __TEXT segment (usually follows)
            # But just taking the first __text section is usually correct for this simple case
            found_text_section = True
            # Look for offset and size in subsequent lines
            for j in range(i+1, i+10):
                if j >= len(lines): break
                parts = lines[j].strip().split()
                if len(parts) >= 2:
                    if parts[0] == 'offset':
                        offset = int(parts[1])
                    elif parts[0] == 'size':
                        size = int(parts[1], 16) # size is usually hex in otool output? No, otool -l output is decimal usually? 
                        # Wait, otool -l output:
                        #  offset 16384
                        #  size 0x0000000000000024
                        # It seems size is hex (prefixed with 0x) or decimal?
                        # Let's check typical output.
                        # usually: size 0x000000...
                        if parts[1].startswith('0x'):
                             size = int(parts[1], 16)
                        else:
                             size = int(parts[1])
            break
    
    if not found_text_section:
        print("Error: __text section not found")
        sys.exit(1)

    print(f"Extracting {size} bytes from offset {offset}")

    with open(input_path, 'rb') as f:
        f.seek(offset)
        data = f.read(size)
    
    with open(output_path, 'wb') as f:
        f.write(data)

    print(f"Wrote {len(data)} bytes to {output_path}")

if __name__ == '__main__':
    main()
