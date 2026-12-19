#!/bin/bash
# Lance chaque programme et verifie son comportement, pas seulement son code retour.
cd "$(dirname "$0")/.."
ok=0; ko=0
verifier() { if [ "$2" = "$3" ]; then echo "PASS $1"; ok=$((ok+1)); else echo "FAIL $1: attendu '$3', obtenu '$2'"; ko=$((ko+1)); fi; }

for n in 2 5 30 100; do
    sortie=$(timeout 20 bin/anneau $n 2>&1); code=$?
    verifier "anneau $n: code retour" $code 0
    verifier "anneau $n: comptage" "$(grep -c "nombre de processus = $n$" <<< "$sortie")" 1
    verifier "anneau $n: un seul elu" "$(grep -c 'je suis elu' <<< "$sortie")" 1
    verifier "anneau $n: les autres le connaissent" "$(grep -c "l'elu est" <<< "$sortie")" $((n-1))
    verifier "anneau $n: fin propre" "$(tail -1 <<< "$sortie")" "$n/$n processus termines proprement"
done
for n in 0 1 101 abc; do timeout 5 bin/anneau $n 2>/dev/null; verifier "anneau $n refuse" $? 1; done

for cas in "2 1 6" "5 3 12" "1 1 4"; do
    read -r np nc nb <<< "$cas"
    sortie=$(timeout 30 bin/piscine $np $nc $nb)
    verifier "piscine $cas: tous finis" $? 0
    # Recalcule les maximums depuis la trace, sans croire le resume du programme.
    max=$(awk '/prend un panier/{b++;if(b>B)B=b} /rend le panier/{b--} /entre en/{c++;if(c>C)C=c} /sort de/{c--} END{print (B<='$np' && C<='$nc')?"oui":"non"}' <<< "$sortie")
    verifier "piscine $cas: limites respectees" "$max" oui
done
timeout 30 bin/piscine 1 2 6 --mauvais-ordre > /dev/null 2>&1; verifier "mauvais ordre: blocage detecte" $? 1

# Valeurs calculees a la main pour le projet 1.
o=$(bin/ordonnancement 2)
verifier "ordonnancement" "$(grep -oE 'attente [0-9.]+' <<< "$o" | cut -d' ' -f2 | xargs)" "$(cat tests/attentes.txt)"
echo "$ok reussis, $ko echoues"; [ $ko -eq 0 ]
