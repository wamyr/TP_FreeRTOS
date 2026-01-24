# 4. Écriture d’un driver
## 4.1 Configuration de l'ioc :

<img width="232" height="177" alt="image" src="https://github.com/user-attachments/assets/61b53a8f-8db1-4eed-9e1c-21f2898dd8b5" />

Nous avons configuré les pins PB15 à PB11 pour communiquer avec le capteur avec un protocole SPI. La pin NSS est configurée en exti car permet de recevoir une interruption lorsque l'on reçoit quelque chose du capteur ce qui est pertinent lorsque l'on fait du noyau temps réel.

<img width="485" height="566" alt="image" src="https://github.com/user-attachments/assets/c918bbec-be1e-48fa-86fb-450ab4809960" />

Nous avons configuré le SPI2 de la manière ci-dessus. Cette configuration n'est pas la plus rapide mais permet d'être sûr de recevoir des données.

## 4.2 Configuration du driver :
La première étape est de vérifier que l'on communique bien avec le capteur et ensuite de le configurer en écrivant dans ses registres afin d'ensuite pouvoir lire des valeurs dedans. 
Pour cela nous avons écrit deux fonctions : id_capteur() et ConfigSensor() .
Ces fonctions sont appelées par les tâches task_IdSensor() et task_configSensor() qui sont initialement suspendues. En effet, nous voulions pouvoir configurer le capteur quand on le souhaitait à l'aide du shell. 
Idéalement, lorsque la bonne configuration sera trouvée. Il sera pertinent d'utiliser une tâche de priorité supérieur aux autres qui configure le capteur et se détruit car elle n'aura plus d'utilité. (En gardant la possibilité de recréer cette tâche si nécessaire, en cas d'erreur par exemple).

## 4.3 Récupération des données du capteur :
Nous avons exploré la datasheet du capteur afin de trouver les registres permettant de lire les valeurs de l'accéléromètre. Pour être sûr d'être toujours à jours sur les données reçus, nous avons décidé d'utiliser le callback de la pin NSS. Effectivement, cela permet de débloquer une tâche avec un sémaphore, ici Task_ReadSensor(), qui appelle la fonction ReadSensor() qui vient lire les données, les sépares en 3 valeurs x, y et z et les stocks dans une QUEUE. Pour simplifier ces étapes nous utiliser des structures qui permettent de ordonner MSB et LSB en x, y et z.
Nous n'avons pas encore pris en compte la résolution dans cette étape ce qui fait que les résultats ne sont pas encore exploitable :

<img width="477" height="439" alt="Capture d&#39;écran 2026-01-13 120214" src="https://github.com/user-attachments/assets/d33ba140-1ad3-4a01-bcf1-4c085c274259" />

La prochaine étape serait de corriger trois problèmes : 
- la résolution en configurant correctement capteur en fonction de notre application,
- obtenir une valeur moyenne de x, y et z car, actuellement, s'il y a une erreur de mesure, rien n'est pris en compte,
- La queue fonctionne en FIFO, donc on n'est pas nécessairement à jour sur les valeurs de l'accéléromètre lorsqu'on les affiche.

Idéalement, une fois le capteur configuré, il aurait fallu modifier les tâches Task_ReadSensor() et task_DisplaySensor() pour que lorsque l'on veut lire la valeur de l'accéléromètre, on :
- autorise (sémaphore + buffer) le stockage dans une queue des valeurs de x, y et z,
- réalise la moyenne de ces valeurs sans oublier le formatages de celles-ci selon la résolution employée,
- afficher ces valeurs.

Finalement, une gestion des possibles erreurs de préemption aurait été pertinente notamment lors de la lecture des données du capteurs pour éviter des valeur abérantes. 



