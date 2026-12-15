#!/usr/bin/env bash
set -eu
book=${1:-address_book.txt}

while true; do
    printf '\n[a] Create  [b] View  [c] Insert  [d] Delete  [e] Modify  [f] Exit\nChoice: '
    read -r choice || break
    case $choice in
        a) : > "$book"; echo 'Empty address book created.' ;;
        b) if [[ -s $book ]]; then
               while IFS='|' read -r name phone; do
                   printf '%-12s %s\n' "$name" "$phone"
               done < "$book"
           else echo 'No records.'; fi ;;
        c|d|e)
            [[ -f $book ]] || { echo 'Create the book first.'; continue; }
            printf 'Name (unique key): '
            read -r name || break
            [[ -n $name && $name != *'|'* ]] || { echo 'Invalid name.'; continue; }
            # Match the full key literally, not as a regular expression.
            found=0
            while IFS='|' read -r key _; do
                if [[ $key == "$name" ]]; then found=1; break; fi
            done < "$book"
            if [[ $choice == c && $found == 1 ]]; then echo 'Name already exists.'; continue; fi
            if [[ $choice != c && $found == 0 ]]; then echo 'Name not found.'; continue; fi
            if [[ $choice != d ]]; then
                printf 'Phone: '
                read -r phone || break
                [[ -n $phone && $phone != *'|'* ]] || { echo 'Invalid phone.'; continue; }
            fi
            case $choice in
                c) printf '%s|%s\n' "$name" "$phone" >> "$book"; echo 'Inserted.' ;;
                d|e)
                    # Write a replacement file before moving it over the original.
                    tmp=$(mktemp -- "${book}.XXXXXX")
                    trap 'rm -f -- "$tmp"' EXIT
                    while IFS='|' read -r key value; do
                        if [[ $key != "$name" ]]; then
                            printf '%s|%s\n' "$key" "$value"
                        elif [[ $choice == e ]]; then
                            printf '%s|%s\n' "$key" "$phone"
                        fi
                    done < "$book" > "$tmp"
                    mv -- "$tmp" "$book"
                    trap - EXIT
                    if [[ $choice == e ]]; then echo 'Modified.'; else echo 'Deleted.'; fi ;;
            esac ;;
        f) echo 'Address book closed.'; break ;;
        *) echo 'Choose a through f.' ;;
    esac
done
